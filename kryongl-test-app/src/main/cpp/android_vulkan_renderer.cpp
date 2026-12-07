#define VK_USE_PLATFORM_ANDROID_KHR 1
#include <jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_android.h>
#include "triangle_shaders_spv.hpp"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

class AndroidVulkanRenderer {
public:
    bool Initialize(JNIEnv* env, jobject surface, std::string& error) {
        window_ = ANativeWindow_fromSurface(env, surface);
        if (!window_) return Fail(error, "ANativeWindow_fromSurface failed");
        if (!CreateInstance(error) || !CreateSurface(error) ||
            !SelectPhysicalDevice(error) || !CreateDevice(error) ||
            !CreateSwapchain(error) || !CreateRenderPass(error) ||
            !CreateGraphicsPipeline(error) || !CreateFramebuffers(error) || !CreateCommands(error) ||
            !CreateSynchronization(error)) {
            return false;
        }
        return true;
    }

    ~AndroidVulkanRenderer() {
        if (device_ != VK_NULL_HANDLE) vkDeviceWaitIdle(device_);
        for (VkFence fence : inFlight_) if (fence) vkDestroyFence(device_, fence, nullptr);
        for (VkSemaphore semaphore : imageReady_) if (semaphore) vkDestroySemaphore(device_, semaphore, nullptr);
        for (VkSemaphore semaphore : renderDone_) if (semaphore) vkDestroySemaphore(device_, semaphore, nullptr);
        if (pipeline_) vkDestroyPipeline(device_, pipeline_, nullptr);
        if (pipelineLayout_) vkDestroyPipelineLayout(device_, pipelineLayout_, nullptr);
        if (commandPool_) vkDestroyCommandPool(device_, commandPool_, nullptr);
        for (VkFramebuffer framebuffer : framebuffers_) vkDestroyFramebuffer(device_, framebuffer, nullptr);
        if (renderPass_) vkDestroyRenderPass(device_, renderPass_, nullptr);
        for (VkImageView view : imageViews_) vkDestroyImageView(device_, view, nullptr);
        if (swapchain_) vkDestroySwapchainKHR(device_, swapchain_, nullptr);
        if (device_) vkDestroyDevice(device_, nullptr);
        if (surface_) vkDestroySurfaceKHR(instance_, surface_, nullptr);
        if (instance_) vkDestroyInstance(instance_, nullptr);
        if (window_) ANativeWindow_release(window_);
    }

    bool Draw(std::string& error) {
        if (device_ == VK_NULL_HANDLE || swapchain_ == VK_NULL_HANDLE) {
            error = "Renderer is not initialized";
            return false;
        }
        vkWaitForFences(device_, 1, &inFlight_[0], VK_TRUE, UINT64_MAX);
        std::uint32_t imageIndex = 0;
        VkResult result = vkAcquireNextImageKHR(
            device_, swapchain_, UINT64_MAX, imageReady_[0], VK_NULL_HANDLE, &imageIndex);
        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            error = "Swapchain needs recreation after a surface resize";
            return false;
        }
        if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
            error = "vkAcquireNextImageKHR failed: " + std::to_string(result);
            return false;
        }

        vkResetFences(device_, 1, &inFlight_[0]);
        vkResetCommandBuffer(commandBuffers_[imageIndex], 0);
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        if (vkBeginCommandBuffer(commandBuffers_[imageIndex], &begin) != VK_SUCCESS) {
            error = "vkBeginCommandBuffer failed";
            return false;
        }

        VkClearValue clear{};
        clear.color = {{0.035f, 0.075f, 0.13f, 1.0f}};
        VkRenderPassBeginInfo renderBegin{};
        renderBegin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderBegin.renderPass = renderPass_;
        renderBegin.framebuffer = framebuffers_[imageIndex];
        renderBegin.renderArea.extent = extent_;
        renderBegin.clearValueCount = 1;
        renderBegin.pClearValues = &clear;
        vkCmdBeginRenderPass(commandBuffers_[imageIndex], &renderBegin, VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(commandBuffers_[imageIndex], VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
        vkCmdDraw(commandBuffers_[imageIndex], 3, 1, 0, 0);
        vkCmdEndRenderPass(commandBuffers_[imageIndex]);
        if (vkEndCommandBuffer(commandBuffers_[imageIndex]) != VK_SUCCESS) {
            error = "vkEndCommandBuffer failed";
            return false;
        }

        const VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo submit{};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit.waitSemaphoreCount = 1;
        submit.pWaitSemaphores = &imageReady_[0];
        submit.pWaitDstStageMask = &waitStage;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &commandBuffers_[imageIndex];
        submit.signalSemaphoreCount = 1;
        submit.pSignalSemaphores = &renderDone_[0];
        if (vkQueueSubmit(graphicsQueue_, 1, &submit, inFlight_[0]) != VK_SUCCESS) {
            error = "vkQueueSubmit failed";
            return false;
        }

        VkPresentInfoKHR present{};
        present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        present.waitSemaphoreCount = 1;
        present.pWaitSemaphores = &renderDone_[0];
        present.swapchainCount = 1;
        present.pSwapchains = &swapchain_;
        present.pImageIndices = &imageIndex;
        result = vkQueuePresentKHR(presentQueue_, &present);
        if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
            error = "vkQueuePresentKHR failed: " + std::to_string(result);
            return false;
        }
        return true;
    }

    std::string DeviceName() const { return deviceName_; }

private:
    static bool Fail(std::string& error, const char* message) {
        error = message;
        return false;
    }

    bool CreateInstance(std::string& error) {
        const char* extensions[] = {
            VK_KHR_SURFACE_EXTENSION_NAME,
            VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
        };
        VkApplicationInfo app{};
        app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app.pApplicationName = "KryonGL Android Test Lab";
        app.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
        app.pEngineName = "KryonGL";
        app.engineVersion = VK_MAKE_VERSION(0, 1, 0);
        app.apiVersion = VK_API_VERSION_1_0;
        VkInstanceCreateInfo create{};
        create.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        create.pApplicationInfo = &app;
        create.enabledExtensionCount = 2;
        create.ppEnabledExtensionNames = extensions;
        const VkResult result = vkCreateInstance(&create, nullptr, &instance_);
        if (result != VK_SUCCESS) {
            error = "vkCreateInstance failed: " + std::to_string(result);
            return false;
        }
        return true;
    }

    bool CreateSurface(std::string& error) {
        VkAndroidSurfaceCreateInfoKHR create{};
        create.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
        create.window = window_;
        const VkResult result = vkCreateAndroidSurfaceKHR(instance_, &create, nullptr, &surface_);
        if (result != VK_SUCCESS) {
            error = "vkCreateAndroidSurfaceKHR failed: " + std::to_string(result);
            return false;
        }
        return true;
    }

    bool SelectPhysicalDevice(std::string& error) {
        std::uint32_t count = 0;
        if (vkEnumeratePhysicalDevices(instance_, &count, nullptr) != VK_SUCCESS || count == 0)
            return Fail(error, "No Vulkan physical devices found");
        std::vector<VkPhysicalDevice> devices(count);
        vkEnumeratePhysicalDevices(instance_, &count, devices.data());
        for (VkPhysicalDevice candidate : devices) {
            std::uint32_t familyCount = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &familyCount, nullptr);
            std::vector<VkQueueFamilyProperties> families(familyCount);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate, &familyCount, families.data());
            std::uint32_t graphics = UINT32_MAX;
            std::uint32_t present = UINT32_MAX;
            for (std::uint32_t i = 0; i < familyCount; ++i) {
                if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) graphics = i;
                VkBool32 supported = VK_FALSE;
                vkGetPhysicalDeviceSurfaceSupportKHR(candidate, i, surface_, &supported);
                if (supported) present = i;
            }
            if (graphics == UINT32_MAX || present == UINT32_MAX) continue;
            std::uint32_t extensionCount = 0;
            vkEnumerateDeviceExtensionProperties(candidate, nullptr, &extensionCount, nullptr);
            std::vector<VkExtensionProperties> extensions(extensionCount);
            vkEnumerateDeviceExtensionProperties(candidate, nullptr, &extensionCount, extensions.data());
            const bool hasSwapchain = std::any_of(extensions.begin(), extensions.end(),
                [](const VkExtensionProperties& extension) {
                    return std::string(extension.extensionName) == VK_KHR_SWAPCHAIN_EXTENSION_NAME;
                });
            if (!hasSwapchain) continue;
            physicalDevice_ = candidate;
            graphicsFamily_ = graphics;
            presentFamily_ = present;
            VkPhysicalDeviceProperties properties{};
            vkGetPhysicalDeviceProperties(candidate, &properties);
            deviceName_ = properties.deviceName;
            return true;
        }
        return Fail(error, "No GPU supports both graphics and Android presentation");
    }

    bool CreateDevice(std::string& error) {
        const float priority = 1.0f;
        std::vector<VkDeviceQueueCreateInfo> queues;
        VkDeviceQueueCreateInfo graphics{};
        graphics.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        graphics.queueFamilyIndex = graphicsFamily_;
        graphics.queueCount = 1;
        graphics.pQueuePriorities = &priority;
        queues.push_back(graphics);
        if (presentFamily_ != graphicsFamily_) {
            VkDeviceQueueCreateInfo present = graphics;
            present.queueFamilyIndex = presentFamily_;
            queues.push_back(present);
        }
        const char* extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
        VkDeviceCreateInfo create{};
        create.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        create.queueCreateInfoCount = static_cast<std::uint32_t>(queues.size());
        create.pQueueCreateInfos = queues.data();
        create.enabledExtensionCount = 1;
        create.ppEnabledExtensionNames = extensions;
        const VkResult result = vkCreateDevice(physicalDevice_, &create, nullptr, &device_);
        if (result != VK_SUCCESS) {
            error = "vkCreateDevice failed: " + std::to_string(result);
            return false;
        }
        vkGetDeviceQueue(device_, graphicsFamily_, 0, &graphicsQueue_);
        vkGetDeviceQueue(device_, presentFamily_, 0, &presentQueue_);
        return true;
    }

    bool CreateSwapchain(std::string& error) {
        VkSurfaceCapabilitiesKHR capabilities{};
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice_, surface_, &capabilities);
        std::uint32_t formatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice_, surface_, &formatCount, nullptr);
        if (formatCount == 0) return Fail(error, "Surface has no supported formats");
        std::vector<VkSurfaceFormatKHR> formats(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice_, surface_, &formatCount, formats.data());
        VkSurfaceFormatKHR chosen = formats[0];
        for (const auto& format : formats) {
            if (format.format == VK_FORMAT_R8G8B8A8_UNORM ||
                format.format == VK_FORMAT_B8G8R8A8_UNORM) { chosen = format; break; }
        }
        surfaceFormat_ = chosen.format;
        extent_ = capabilities.currentExtent;
        if (extent_.width == UINT32_MAX) {
            extent_.width = static_cast<std::uint32_t>(ANativeWindow_getWidth(window_));
            extent_.height = static_cast<std::uint32_t>(ANativeWindow_getHeight(window_));
        }
        std::uint32_t imageCount = capabilities.minImageCount + 1;
        if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount)
            imageCount = capabilities.maxImageCount;
        VkSwapchainCreateInfoKHR create{};
        create.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        create.surface = surface_;
        create.minImageCount = imageCount;
        create.imageFormat = chosen.format;
        create.imageColorSpace = chosen.colorSpace;
        create.imageExtent = extent_;
        create.imageArrayLayers = 1;
        create.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        const std::uint32_t familyIndices[] = {graphicsFamily_, presentFamily_};
        if (graphicsFamily_ != presentFamily_) {
            create.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            create.queueFamilyIndexCount = 2;
            create.pQueueFamilyIndices = familyIndices;
        } else {
            create.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }
        create.preTransform = capabilities.currentTransform;
        create.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        create.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        create.clipped = VK_TRUE;
        const VkResult result = vkCreateSwapchainKHR(device_, &create, nullptr, &swapchain_);
        if (result != VK_SUCCESS) {
            error = "vkCreateSwapchainKHR failed: " + std::to_string(result);
            return false;
        }
        vkGetSwapchainImagesKHR(device_, swapchain_, &imageCount, nullptr);
        images_.resize(imageCount);
        vkGetSwapchainImagesKHR(device_, swapchain_, &imageCount, images_.data());
        imageViews_.resize(imageCount);
        for (std::size_t i = 0; i < images_.size(); ++i) {
            VkImageViewCreateInfo view{};
            view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            view.image = images_[i];
            view.viewType = VK_IMAGE_VIEW_TYPE_2D;
            view.format = surfaceFormat_;
            view.components = {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                               VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY};
            view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            view.subresourceRange.levelCount = 1;
            view.subresourceRange.layerCount = 1;
            if (vkCreateImageView(device_, &view, nullptr, &imageViews_[i]) != VK_SUCCESS)
                return Fail(error, "vkCreateImageView failed");
        }
        return true;
    }

    bool CreateRenderPass(std::string& error) {
        VkAttachmentDescription color{};
        color.format = surfaceFormat_;
        color.samples = VK_SAMPLE_COUNT_1_BIT;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        VkAttachmentReference reference{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &reference;
        VkRenderPassCreateInfo create{};
        create.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        create.attachmentCount = 1;
        create.pAttachments = &color;
        create.subpassCount = 1;
        create.pSubpasses = &subpass;

        VkSubpassDependency dependencies[2]{};
        dependencies[0].srcSubpass = VK_SUBPASS_EXTERNAL;
        dependencies[0].dstSubpass = 0;
        dependencies[0].srcStageMask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        dependencies[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependencies[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        dependencies[1].srcSubpass = 0;
        dependencies[1].dstSubpass = VK_SUBPASS_EXTERNAL;
        dependencies[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependencies[1].dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
        dependencies[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        create.dependencyCount = 2;
        create.pDependencies = dependencies;

        const VkResult result = vkCreateRenderPass(device_, &create, nullptr, &renderPass_);
        if (result != VK_SUCCESS) {
            error = "vkCreateRenderPass failed: " + std::to_string(result);
            return false;
        }
        return true;
    }


    bool CreateGraphicsPipeline(std::string& error) {
        VkShaderModuleCreateInfo shaderInfo{};
        shaderInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shaderInfo.codeSize = sizeof(kryongl::shaders::TriangleVertex);
        shaderInfo.pCode = kryongl::shaders::TriangleVertex;
        VkShaderModule vertexShader{};
        VkResult result = vkCreateShaderModule(device_, &shaderInfo, nullptr, &vertexShader);
        if (result != VK_SUCCESS) {
            error = "Vertex shader module creation failed: " + std::to_string(result);
            return false;
        }

        shaderInfo.codeSize = sizeof(kryongl::shaders::TriangleFragment);
        shaderInfo.pCode = kryongl::shaders::TriangleFragment;
        VkShaderModule fragmentShader{};
        result = vkCreateShaderModule(device_, &shaderInfo, nullptr, &fragmentShader);
        if (result != VK_SUCCESS) {
            vkDestroyShaderModule(device_, vertexShader, nullptr);
            error = "Fragment shader module creation failed: " + std::to_string(result);
            return false;
        }

        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = vertexShader;
        stages[0].pName = "main";
        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = fragmentShader;
        stages[1].pName = "main";

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        VkPipelineInputAssemblyStateCreateInfo assembly{};
        assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkViewport viewport{};
        viewport.width = static_cast<float>(extent_.width);
        viewport.height = static_cast<float>(extent_.height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        VkRect2D scissor{};
        scissor.extent = extent_;
        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.pViewports = &viewport;
        viewportState.scissorCount = 1;
        viewportState.pScissors = &scissor;

        VkPipelineRasterizationStateCreateInfo raster{};
        raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        raster.polygonMode = VK_POLYGON_MODE_FILL;
        raster.cullMode = VK_CULL_MODE_NONE;
        raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        raster.lineWidth = 1.0f;

        VkPipelineMultisampleStateCreateInfo multisample{};
        multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState blendAttachment{};
        blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                          VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        VkPipelineColorBlendStateCreateInfo blend{};
        blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        blend.attachmentCount = 1;
        blend.pAttachments = &blendAttachment;

        VkPipelineLayoutCreateInfo layout{};
        layout.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        result = vkCreatePipelineLayout(device_, &layout, nullptr, &pipelineLayout_);
        if (result != VK_SUCCESS) {
            vkDestroyShaderModule(device_, fragmentShader, nullptr);
            vkDestroyShaderModule(device_, vertexShader, nullptr);
            error = "vkCreatePipelineLayout failed: " + std::to_string(result);
            return false;
        }

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = stages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &assembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &raster;
        pipelineInfo.pMultisampleState = &multisample;
        pipelineInfo.pColorBlendState = &blend;
        pipelineInfo.layout = pipelineLayout_;
        pipelineInfo.renderPass = renderPass_;
        pipelineInfo.subpass = 0;
        result = vkCreateGraphicsPipelines(device_, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline_);
        vkDestroyShaderModule(device_, fragmentShader, nullptr);
        vkDestroyShaderModule(device_, vertexShader, nullptr);
        if (result != VK_SUCCESS) {
            error = "vkCreateGraphicsPipelines failed: " + std::to_string(result);
            return false;
        }
        return true;
    }

    bool CreateFramebuffers(std::string& error) {
        framebuffers_.resize(imageViews_.size());
        for (std::size_t i = 0; i < imageViews_.size(); ++i) {
            VkFramebufferCreateInfo create{};
            create.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            create.renderPass = renderPass_;
            create.attachmentCount = 1;
            create.pAttachments = &imageViews_[i];
            create.width = extent_.width;
            create.height = extent_.height;
            create.layers = 1;
            if (vkCreateFramebuffer(device_, &create, nullptr, &framebuffers_[i]) != VK_SUCCESS)
                return Fail(error, "vkCreateFramebuffer failed");
        }
        return true;
    }

    bool CreateCommands(std::string& error) {
        VkCommandPoolCreateInfo pool{};
        pool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        pool.queueFamilyIndex = graphicsFamily_;
        pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        if (vkCreateCommandPool(device_, &pool, nullptr, &commandPool_) != VK_SUCCESS)
            return Fail(error, "vkCreateCommandPool failed");
        commandBuffers_.resize(framebuffers_.size());
        VkCommandBufferAllocateInfo allocate{};
        allocate.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocate.commandPool = commandPool_;
        allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocate.commandBufferCount = static_cast<std::uint32_t>(commandBuffers_.size());
        if (vkAllocateCommandBuffers(device_, &allocate, commandBuffers_.data()) != VK_SUCCESS)
            return Fail(error, "vkAllocateCommandBuffers failed");
        return true;
    }

    bool CreateSynchronization(std::string& error) {
        VkSemaphoreCreateInfo semaphore{};
        semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        VkFenceCreateInfo fence{};
        fence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        if (vkCreateSemaphore(device_, &semaphore, nullptr, &imageReady_[0]) != VK_SUCCESS ||
            vkCreateSemaphore(device_, &semaphore, nullptr, &renderDone_[0]) != VK_SUCCESS ||
            vkCreateFence(device_, &fence, nullptr, &inFlight_[0]) != VK_SUCCESS)
            return Fail(error, "Vulkan synchronization object creation failed");
        return true;
    }

    ANativeWindow* window_{};
    VkInstance instance_{};
    VkSurfaceKHR surface_{};
    VkPhysicalDevice physicalDevice_{};
    VkDevice device_{};
    VkQueue graphicsQueue_{};
    VkQueue presentQueue_{};
    std::uint32_t graphicsFamily_{};
    std::uint32_t presentFamily_{};
    VkSwapchainKHR swapchain_{};
    VkFormat surfaceFormat_{VK_FORMAT_UNDEFINED};
    VkExtent2D extent_{};
    std::vector<VkImage> images_;
    std::vector<VkImageView> imageViews_;
    VkRenderPass renderPass_{};
    VkPipelineLayout pipelineLayout_{};
    VkPipeline pipeline_{};
    std::vector<VkFramebuffer> framebuffers_;
    VkCommandPool commandPool_{};
    std::vector<VkCommandBuffer> commandBuffers_;
    VkSemaphore imageReady_[1]{};
    VkSemaphore renderDone_[1]{};
    VkFence inFlight_[1]{};
    std::string deviceName_;
};


namespace {
std::unique_ptr<AndroidVulkanRenderer> gRenderer;
std::mutex gRendererMutex;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_kryongl_testapp_NativeBridge_startRenderer(JNIEnv* env, jobject, jobject surface) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    gRenderer.reset();
    auto renderer = std::make_unique<AndroidVulkanRenderer>();
    std::string error;
    if (!renderer->Initialize(env, surface, error)) {
        return env->NewStringUTF(("Vulkan surface initialization failed: " + error).c_str());
    }
    const std::string message = "Vulkan renderer ready\nGPU: " + renderer->DeviceName() +
        "\nAndroid surface + swapchain + render pass created.";
    gRenderer = std::move(renderer);
    return env->NewStringUTF(message.c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_kryongl_testapp_NativeBridge_drawFrame(JNIEnv* env, jobject) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    if (!gRenderer) {
        return env->NewStringUTF("Renderer is not initialized");
    }

    std::string error;
    if (!gRenderer->Draw(error)) {
        return env->NewStringUTF(error.c_str());
    }
    return env->NewStringUTF("");
}

extern "C" JNIEXPORT void JNICALL
Java_com_kryongl_testapp_NativeBridge_stopRenderer(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gRendererMutex);
    gRenderer.reset();
}
