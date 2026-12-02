#include "../../core/backend.hpp"

#include <vulkan/vulkan.h>

#if defined(KRYONGL_HAS_SDL2)
#include <SDL.h>
#include <SDL_vulkan.h>
#endif

#include <string>
#include <utility>
#include <vector>

namespace kryongl::detail {
namespace {

class VulkanBackend final : public BackendContext {
public:
    VulkanBackend(VkInstance instance, VkSurfaceKHR surface, std::vector<std::string> deviceNames)
        : instance_(instance), surface_(surface), deviceNames_(std::move(deviceNames)) {}

    ~VulkanBackend() override {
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

private:
    VkInstance instance_{VK_NULL_HANDLE};
    VkSurfaceKHR surface_{VK_NULL_HANDLE};
    std::vector<std::string> deviceNames_;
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
        if (SDL_Vulkan_GetInstanceExtensions(
                window, &extensionCount, enabledExtensions.data()) != SDL_TRUE) {
            return {};
        }
    }
#else
    if (nativeWindowHandle != nullptr) {
        return {};
    }
#endif

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &applicationInfo;
    createInfo.enabledExtensionCount = static_cast<std::uint32_t>(enabledExtensions.size());
    createInfo.ppEnabledExtensionNames =
        enabledExtensions.empty() ? nullptr : enabledExtensions.data();

    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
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

    try {
        std::uint32_t deviceCount = 0;
        if (vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr) != VK_SUCCESS ||
            deviceCount == 0) {
            if (surface != VK_NULL_HANDLE) {
                vkDestroySurfaceKHR(instance, surface, nullptr);
            }
            vkDestroyInstance(instance, nullptr);
            return {};
        }

        std::vector<VkPhysicalDevice> devices(deviceCount);
        if (vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()) != VK_SUCCESS) {
            if (surface != VK_NULL_HANDLE) {
                vkDestroySurfaceKHR(instance, surface, nullptr);
            }
            vkDestroyInstance(instance, nullptr);
            return {};
        }

        std::vector<std::string> deviceNames;
        deviceNames.reserve(deviceCount);
        for (const VkPhysicalDevice device : devices) {
            VkPhysicalDeviceProperties properties{};
            vkGetPhysicalDeviceProperties(device, &properties);
            deviceNames.emplace_back(properties.deviceName);
        }

        return std::make_unique<VulkanBackend>(instance, surface, std::move(deviceNames));
    } catch (...) {
        if (surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(instance, surface, nullptr);
        }
        vkDestroyInstance(instance, nullptr);
        return {};
    }
}

} // namespace kryongl
