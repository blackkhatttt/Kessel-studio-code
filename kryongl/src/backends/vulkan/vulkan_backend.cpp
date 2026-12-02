#include "../../core/backend.hpp"

#include <vulkan/vulkan.h>

#if defined(KRYONGL_HAS_SDL2)
#include <SDL.h>
#include <SDL_vulkan.h>
#endif

#include <algorithm>
#include <array>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace kryongl::detail {
namespace {

struct QueueFamilySelection {
    std::uint32_t graphics{std::numeric_limits<std::uint32_t>::max()};
    std::uint32_t present{std::numeric_limits<std::uint32_t>::max()};

    [[nodiscard]] bool IsComplete() const noexcept {
        return graphics != std::numeric_limits<std::uint32_t>::max() &&
               present != std::numeric_limits<std::uint32_t>::max();
    }
};

bool HasDeviceExtension(VkPhysicalDevice device, const char* extensionName) {
    std::uint32_t count = 0;
    if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr) != VK_SUCCESS) {
        return false;
    }
    std::vector<VkExtensionProperties> extensions(count);
    if (vkEnumerateDeviceExtensionProperties(device, nullptr, &count, extensions.data()) != VK_SUCCESS) {
        return false;
    }
    return std::any_of(extensions.begin(), extensions.end(), [extensionName](const auto& extension) {
        return std::string(extension.extensionName) == extensionName;
    });
}

QueueFamilySelection FindQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface) {
    QueueFamilySelection selection;
    std::uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());

    for (std::uint32_t index = 0; index < count; ++index) {
        if (families[index].queueCount == 0) {
            continue;
        }
        if ((families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0) {
            selection.graphics = index;
        }
        VkBool32 supportsPresent = VK_FALSE;
        if (vkGetPhysicalDeviceSurfaceSupportKHR(device, index, surface, &supportsPresent) == VK_SUCCESS &&
            supportsPresent == VK_TRUE) {
            selection.present = index;
        }
        if (selection.IsComplete()) {
            break;
        }
    }
    return selection;
}

bool HasUsableSwapchain(VkPhysicalDevice device, VkSurfaceKHR surface) {
    if (!HasDeviceExtension(device, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) {
        return false;
    }
    std::uint32_t formatCount = 0;
    std::uint32_t modeCount = 0;
    return vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr) == VK_SUCCESS &&
           vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &modeCount, nullptr) == VK_SUCCESS &&
           formatCount > 0 && modeCount > 0;
}

class VulkanBackend final : public BackendContext {
public:
    VulkanBackend(
        VkInstance instance,
        VkSurfaceKHR surface,
        VkDevice device,
        VkSwapchainKHR swapchain,
        std::vector<std::string> deviceNames,
        std::vector<VkImage> swapchainImages)
        : instance_(instance),
          surface_(surface),
          device_(device),
          swapchain_(swapchain),
          deviceNames_(std::move(deviceNames)),
          swapchainImages_(std::move(swapchainImages)) {}

    ~VulkanBackend() override {
        if (device_ != VK_NULL_HANDLE) {
            if (swapchain_ != VK_NULL_HANDLE) {
                vkDestroySwapchainKHR(device_, swapchain_, nullptr);
            }
            vkDestroyDevice(device_, nullptr);
        }
        if (surface_ != VK_NULL_HANDLE && instance_ != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(instance_, surface_, nullptr);
        }
        if (instance_ != VK_NULL_HANDLE) {
            vkDestroyInstance(instance_, nullptr);
        }
    }

    [[nodiscard]] Backend GetType() const noexcept override { return Backend::Vulkan; }
    [[nodiscard]] std::uint32_t GetPhysicalDeviceCount() const noexcept override {
        return static_cast<std::uint32_t>(deviceNames_.size());
    }
    [[nodiscard]] const char* GetPhysicalDeviceName(std::uint32_t index) const noexcept override {
        return index < deviceNames_.size() ? deviceNames_[index].c_str() : "";
    }
    [[nodiscard]] bool HasPresentationSurface() const noexcept override {
        return surface_ != VK_NULL_HANDLE;
    }
    [[nodiscard]] bool HasSwapchain() const noexcept override {
        return swapchain_ != VK_NULL_HANDLE;
    }
    [[nodiscard]] std::uint32_t GetSwapchainImageCount() const noexcept override {
        return static_cast<std::uint32_t>(swapchainImages_.size());
    }

private:
    VkInstance instance_{VK_NULL_HANDLE};
    VkSurfaceKHR surface_{VK_NULL_HANDLE};
    VkDevice device_{VK_NULL_HANDLE};
    VkSwapchainKHR swapchain_{VK_NULL_HANDLE};
    std::vector<std::string> deviceNames_;
    std::vector<VkImage> swapchainImages_;
};

} // namespace

std::unique_ptr<BackendContext> CreateVulkanBackend(
    const ApplicationInfo& application,
    void* nativeWindowHandle) noexcept {
    const std::string applicationName(application.name);

    VkApplicationInfo applicationInfo{};
    applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    applicationInfo.pApplicationName = applicationName.c_str();
    applicationInfo.applicationVersion = application.version;
    applicationInfo.pEngineName = "KryonGL";
    applicationInfo.engineVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
    applicationInfo.apiVersion = VK_API_VERSION_1_0;

    std::vector<const char*> enabledExtensions;
#if defined(KRYONGL_HAS_SDL2)
    if (nativeWindowHandle != nullptr) {
        auto* window = static_cast<SDL_Window*>(nativeWindowHandle);
        unsigned int extensionCount = 0;
        if (SDL_Vulkan_GetInstanceExtensions(window, &extensionCount, nullptr) != SDL_TRUE ||
            extensionCount == 0) {
            return {};
        }
        enabledExtensions.resize(extensionCount);
        if (SDL_Vulkan_GetInstanceExtensions(window, &extensionCount, enabledExtensions.data()) != SDL_TRUE) {
            return {};
        }
    }
#else
    if (nativeWindowHandle != nullptr) {
        return {};
    }
#endif

    VkInstanceCreateInfo instanceInfo{};
    instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceInfo.pApplicationInfo = &applicationInfo;
    instanceInfo.enabledExtensionCount = static_cast<std::uint32_t>(enabledExtensions.size());
    instanceInfo.ppEnabledExtensionNames = enabledExtensions.empty() ? nullptr : enabledExtensions.data();

    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&instanceInfo, nullptr, &instance) != VK_SUCCESS) {
        return {};
    }

    VkSurfaceKHR surface = VK_NULL_HANDLE;
#if defined(KRYONGL_HAS_SDL2)
    if (nativeWindowHandle != nullptr) {
        auto* window = static_cast<SDL_Window*>(nativeWindowHandle);
        if (SDL_Vulkan_CreateSurface(window, instance, &surface) != SDL_TRUE) {
            vkDestroyInstance(instance, nullptr);
            return {};
        }
    }
#endif

    VkDevice logicalDevice = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;

    try {
        std::uint32_t physicalDeviceCount = 0;
        if (vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, nullptr) != VK_SUCCESS ||
            physicalDeviceCount == 0) {
            if (surface != VK_NULL_HANDLE) vkDestroySurfaceKHR(instance, surface, nullptr);
            vkDestroyInstance(instance, nullptr);
            return {};
        }

        std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
        if (vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, physicalDevices.data()) != VK_SUCCESS) {
            if (surface != VK_NULL_HANDLE) vkDestroySurfaceKHR(instance, surface, nullptr);
            vkDestroyInstance(instance, nullptr);
            return {};
        }

        std::vector<std::string> deviceNames;
        deviceNames.reserve(physicalDeviceCount);
        for (VkPhysicalDevice physicalDevice : physicalDevices) {
            VkPhysicalDeviceProperties properties{};
            vkGetPhysicalDeviceProperties(physicalDevice, &properties);
            deviceNames.emplace_back(properties.deviceName);
        }

        if (surface == VK_NULL_HANDLE) {
            return std::make_unique<VulkanBackend>(
                instance, surface, logicalDevice, swapchain, std::move(deviceNames), std::vector<VkImage>{});
        }

        VkPhysicalDevice selectedDevice = VK_NULL_HANDLE;
        QueueFamilySelection selectedQueues{};
        VkSurfaceCapabilitiesKHR surfaceCapabilities{};

        for (VkPhysicalDevice candidate : physicalDevices) {
            const QueueFamilySelection queues = FindQueueFamilies(candidate, surface);
            if (!queues.IsComplete() || !HasUsableSwapchain(candidate, surface)) {
                continue;
            }
            if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(candidate, surface, &surfaceCapabilities) != VK_SUCCESS) {
                continue;
            }
            selectedDevice = candidate;
            selectedQueues = queues;
            break;
        }

        if (selectedDevice == VK_NULL_HANDLE) {
            if (surface != VK_NULL_HANDLE) vkDestroySurfaceKHR(instance, surface, nullptr);
            vkDestroyInstance(instance, nullptr);
            return {};
        }

        const std::array<float, 1> queuePriorities{1.0F};
        std::vector<VkDeviceQueueCreateInfo> queueInfos;
        const std::array<std::uint32_t, 2> queueIndices{selectedQueues.graphics, selectedQueues.present};
        for (std::uint32_t index : queueIndices) {
            const bool alreadyAdded = std::any_of(queueInfos.begin(), queueInfos.end(), [index](const auto& info) {
                return info.queueFamilyIndex == index;
            });
            if (alreadyAdded) continue;
            VkDeviceQueueCreateInfo queueInfo{};
            queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueInfo.queueFamilyIndex = index;
            queueInfo.queueCount = 1;
            queueInfo.pQueuePriorities = queuePriorities.data();
            queueInfos.push_back(queueInfo);
        }

        const char* deviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
        VkPhysicalDeviceFeatures features{};
        VkDeviceCreateInfo deviceInfo{};
        deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.queueCreateInfoCount = static_cast<std::uint32_t>(queueInfos.size());
        deviceInfo.pQueueCreateInfos = queueInfos.data();
        deviceInfo.pEnabledFeatures = &features;
        deviceInfo.enabledExtensionCount = 1;
        deviceInfo.ppEnabledExtensionNames = deviceExtensions;

        if (vkCreateDevice(selectedDevice, &deviceInfo, nullptr, &logicalDevice) != VK_SUCCESS) {
            vkDestroySurfaceKHR(instance, surface, nullptr);
            vkDestroyInstance(instance, nullptr);
            return {};
        }

        std::uint32_t formatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(selectedDevice, surface, &formatCount, nullptr);
        std::vector<VkSurfaceFormatKHR> formats(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(selectedDevice, surface, &formatCount, formats.data());

        VkSurfaceFormatKHR surfaceFormat = formats.front();
        for (const auto& format : formats) {
            if (format.format == VK_FORMAT_B8G8R8A8_UNORM &&
                format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                surfaceFormat = format;
                break;
            }
        }

        std::uint32_t presentModeCount = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(selectedDevice, surface, &presentModeCount, nullptr);
        std::vector<VkPresentModeKHR> presentModes(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(selectedDevice, surface, &presentModeCount, presentModes.data());
        VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;

        std::uint32_t imageCount = surfaceCapabilities.minImageCount + 1;
        if (surfaceCapabilities.maxImageCount > 0 && imageCount > surfaceCapabilities.maxImageCount) {
            imageCount = surfaceCapabilities.maxImageCount;
        }

        VkExtent2D extent = surfaceCapabilities.currentExtent;
        if (extent.width == std::numeric_limits<std::uint32_t>::max()) {
#if defined(KRYONGL_HAS_SDL2)
            int drawableWidth = 0;
            int drawableHeight = 0;
            SDL_Vulkan_GetDrawableSize(static_cast<SDL_Window*>(nativeWindowHandle), &drawableWidth, &drawableHeight);
            extent.width = std::clamp(static_cast<std::uint32_t>(std::max(drawableWidth, 1)),
                surfaceCapabilities.minImageExtent.width, surfaceCapabilities.maxImageExtent.width);
            extent.height = std::clamp(static_cast<std::uint32_t>(std::max(drawableHeight, 1)),
                surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height);
#else
            extent = surfaceCapabilities.minImageExtent;
#endif
        }

        VkCompositeAlphaFlagBitsKHR compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        constexpr std::array<VkCompositeAlphaFlagBitsKHR, 4> alphaModes{
            VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
            VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
            VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
            VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR
        };
        for (auto mode : alphaModes) {
            if ((surfaceCapabilities.supportedCompositeAlpha & mode) != 0) {
                compositeAlpha = mode;
                break;
            }
        }

        const std::array<std::uint32_t, 2> sharingIndices{selectedQueues.graphics, selectedQueues.present};
        VkSwapchainCreateInfoKHR swapchainInfo{};
        swapchainInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        swapchainInfo.surface = surface;
        swapchainInfo.minImageCount = imageCount;
        swapchainInfo.imageFormat = surfaceFormat.format;
        swapchainInfo.imageColorSpace = surfaceFormat.colorSpace;
        swapchainInfo.imageExtent = extent;
        swapchainInfo.imageArrayLayers = 1;
        swapchainInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        if (selectedQueues.graphics != selectedQueues.present) {
            swapchainInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            swapchainInfo.queueFamilyIndexCount = 2;
            swapchainInfo.pQueueFamilyIndices = sharingIndices.data();
        } else {
            swapchainInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }
        swapchainInfo.preTransform = surfaceCapabilities.currentTransform;
        swapchainInfo.compositeAlpha = compositeAlpha;
        swapchainInfo.presentMode = presentMode;
        swapchainInfo.clipped = VK_TRUE;

        if (vkCreateSwapchainKHR(logicalDevice, &swapchainInfo, nullptr, &swapchain) != VK_SUCCESS) {
            vkDestroyDevice(logicalDevice, nullptr);
            vkDestroySurfaceKHR(instance, surface, nullptr);
            vkDestroyInstance(instance, nullptr);
            return {};
        }

        std::uint32_t swapchainImageCount = 0;
        if (vkGetSwapchainImagesKHR(logicalDevice, swapchain, &swapchainImageCount, nullptr) != VK_SUCCESS ||
            swapchainImageCount == 0) {
            vkDestroySwapchainKHR(logicalDevice, swapchain, nullptr);
            vkDestroyDevice(logicalDevice, nullptr);
            vkDestroySurfaceKHR(instance, surface, nullptr);
            vkDestroyInstance(instance, nullptr);
            return {};
        }
        std::vector<VkImage> swapchainImages(swapchainImageCount);
        if (vkGetSwapchainImagesKHR(logicalDevice, swapchain, &swapchainImageCount, swapchainImages.data()) != VK_SUCCESS) {
            vkDestroySwapchainKHR(logicalDevice, swapchain, nullptr);
            vkDestroyDevice(logicalDevice, nullptr);
            vkDestroySurfaceKHR(instance, surface, nullptr);
            vkDestroyInstance(instance, nullptr);
            return {};
        }

        return std::make_unique<VulkanBackend>(
            instance, surface, logicalDevice, swapchain, std::move(deviceNames), std::move(swapchainImages));
    } catch (...) {
        if (swapchain != VK_NULL_HANDLE && logicalDevice != VK_NULL_HANDLE) {
            vkDestroySwapchainKHR(logicalDevice, swapchain, nullptr);
        }
        if (logicalDevice != VK_NULL_HANDLE) vkDestroyDevice(logicalDevice, nullptr);
        if (surface != VK_NULL_HANDLE) vkDestroySurfaceKHR(instance, surface, nullptr);
        vkDestroyInstance(instance, nullptr);
        return {};
    }
}

} // namespace kryongl
