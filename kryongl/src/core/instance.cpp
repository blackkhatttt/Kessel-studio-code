#include <kryongl/kryongl.hpp>

#include "backend.hpp"

#include <utility>

namespace kryongl {

struct Instance::Impl {
    explicit Impl(std::unique_ptr<detail::BackendContext> context) noexcept
        : backend(std::move(context)) {}

    std::unique_ptr<detail::BackendContext> backend;
};

Instance::Instance() noexcept = default;
Instance::Instance(std::unique_ptr<Impl> implementation) noexcept
    : implementation_(std::move(implementation)) {}
Instance::~Instance() = default;
Instance::Instance(Instance&& other) noexcept = default;
Instance& Instance::operator=(Instance&& other) noexcept = default;

bool Instance::IsInitialized() const noexcept {
    return implementation_ && implementation_->backend;
}

Backend Instance::GetBackend() const noexcept {
    return IsInitialized() ? implementation_->backend->GetType() : Backend::Null;
}

std::uint32_t Instance::GetPhysicalDeviceCount() const noexcept {
    return IsInitialized() ? implementation_->backend->GetPhysicalDeviceCount() : 0;
}

const char* Instance::GetPhysicalDeviceName(std::uint32_t index) const noexcept {
    return IsInitialized() ? implementation_->backend->GetPhysicalDeviceName(index) : "";
}

bool Instance::HasPresentationSurface() const noexcept {
    return IsInitialized() && implementation_->backend->HasPresentationSurface();
}

bool Instance::HasSwapchain() const noexcept {
    return IsInitialized() && implementation_->backend->HasSwapchain();
}

std::uint32_t Instance::GetSwapchainImageCount() const noexcept {
    return IsInitialized() ? implementation_->backend->GetSwapchainImageCount() : 0;
}

Result CreateInstance(const InstanceCreateInfo& createInfo, Instance& instance) noexcept {
    if (createInfo.application.name.empty()) {
        return Result::InvalidArgument;
    }

    std::unique_ptr<detail::BackendContext> backend;
    switch (createInfo.backend) {
        case Backend::Null:
            if (createInfo.nativeWindowHandle != nullptr) {
                return Result::InvalidArgument;
            }
            backend = detail::CreateNullBackend();
            break;
        case Backend::Vulkan:
#if defined(KRYONGL_HAS_VULKAN)
            backend = detail::CreateVulkanBackend(
                createInfo.application,
                createInfo.nativeWindowHandle);
#else
            return Result::BackendUnavailable;
#endif
            break;
        default:
            return Result::InvalidArgument;
    }

    if (!backend) {
        return Result::InitializationFailed;
    }

    try {
        instance = Instance(std::make_unique<Instance::Impl>(std::move(backend)));
    } catch (...) {
        return Result::InitializationFailed;
    }

    return Result::Success;
}

const char* ToString(Result result) noexcept {
    switch (result) {
        case Result::Success: return "Success";
        case Result::InvalidArgument: return "InvalidArgument";
        case Result::BackendUnavailable: return "BackendUnavailable";
        case Result::InitializationFailed: return "InitializationFailed";
        default: return "Unknown";
    }
}

} // namespace kryongl
