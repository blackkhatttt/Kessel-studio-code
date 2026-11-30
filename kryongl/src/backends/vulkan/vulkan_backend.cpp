#include "../../core/backend.hpp"

#include <vulkan/vulkan.h>

#include <string>
#include <vector>

namespace kryongl::detail {
namespace {

class VulkanBackend final : public BackendContext {
public:
    explicit VulkanBackend(VkInstance instance, std::vector<std::string> deviceNames)
        : instance_(instance), deviceNames_(std::move(deviceNames)) {}

    ~VulkanBackend() override {
        if (instance_ != VK_NULL_HANDLE) {
            vkDestroyInstance(instance_, nullptr);
        }
    }

    [[nodiscard]] Backend GetType() const noexcept override {
        return Backend::Vulkan;
    }

    [[nodiscard]] std::uint32_t GetPhysicalDeviceCount() const noexcept override {
        return static_cast<std::uint32_t>(deviceNames_.size());
    }

    [[nodiscard]] const char* GetPhysicalDeviceName(std::uint32_t index) const noexcept override {
        if (index >= deviceNames_.size()) {
            return "";
        }
        return deviceNames_[index].c_str();
    }

private:
    VkInstance instance_{VK_NULL_HANDLE};
    std::vector<std::string> deviceNames_;
};

} // namespace

std::unique_ptr<BackendContext> CreateVulkanBackend(const ApplicationInfo& application) noexcept {
    const std::string applicationName(application.name);
    VkApplicationInfo applicationInfo{};
    applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    applicationInfo.pApplicationName = applicationName.c_str();
    applicationInfo.applicationVersion = application.version;
    applicationInfo.pEngineName = "KryonGL";
    applicationInfo.engineVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
    applicationInfo.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &applicationInfo;

    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
        return {};
    }

    try {
        std::uint32_t deviceCount = 0;
        if (vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr) != VK_SUCCESS ||
            deviceCount == 0) {
            vkDestroyInstance(instance, nullptr);
            return {};
        }

        std::vector<VkPhysicalDevice> devices(deviceCount);
        if (vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()) != VK_SUCCESS) {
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

        return std::make_unique<VulkanBackend>(instance, std::move(deviceNames));
    } catch (...) {
        vkDestroyInstance(instance, nullptr);
        return {};
    }
}

} // namespace kryongl::detail
