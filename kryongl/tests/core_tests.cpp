#include <kryongl/kryongl.hpp>
#include <iostream>
int main() {
    kryongl::Instance instance;
    kryongl::InstanceCreateInfo info{};
    info.application.name = "KryonGL Core Test";
    info.backend = kryongl::Backend::Null;
    if (kryongl::CreateInstance(info, instance) != kryongl::Result::Success ||
        !instance.IsInitialized() || instance.GetBackend() != kryongl::Backend::Null ||
        instance.GetPhysicalDeviceCount() != 0) {
        std::cerr << "Null backend test failed\n";
        return 1;
    }
    kryongl::InstanceCreateInfo invalidInfo{};
    invalidInfo.application.name = "";
    if (kryongl::CreateInstance(invalidInfo, instance) != kryongl::Result::InvalidArgument) {
        std::cerr << "Invalid application name was accepted\n";
        return 1;
    }
    std::cout << "KryonGL core tests passed\n";
    return 0;
}
