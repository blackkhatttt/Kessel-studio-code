#include <kryongl/kryongl.hpp>

#include <cstdlib>
#include <iostream>

int main() {
    std::cout << "================================\n";
    std::cout << "          KryonGL Test App      \n";
    std::cout << "================================\n";
    std::cout << "KryonGL version: "
              << kryongl::VersionMajor << '.'
              << kryongl::VersionMinor << '.'
              << kryongl::VersionPatch << "\n\n";

    kryongl::InstanceCreateInfo createInfo{};
    createInfo.application.name = "KryonGL Test App";
    createInfo.backend = kryongl::Backend::Vulkan;

    kryongl::Instance instance;
    const kryongl::Result result = kryongl::CreateInstance(createInfo, instance);

    if (result != kryongl::Result::Success) {
        std::cerr << "[FAIL] Vulkan initialization: "
                  << kryongl::ToString(result) << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "[OK] Vulkan backend initialized\n";
    std::cout << "Detected physical devices: "
              << instance.GetPhysicalDeviceCount() << "\n";

    for (std::uint32_t i = 0; i < instance.GetPhysicalDeviceCount(); ++i) {
        std::cout << "  [" << i << "] "
                  << instance.GetPhysicalDeviceName(i) << '\n';
    }

    std::cout << "\nKryonGL Vulkan smoke test passed.\n";
    return EXIT_SUCCESS;
}
