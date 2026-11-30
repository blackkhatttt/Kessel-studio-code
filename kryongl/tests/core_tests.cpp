#include <kryongl/kryongl.hpp>

#include <iostream>

int main() {
    kryongl::Instance instance;
    kryongl::InstanceCreateInfo info{};
    info.application.name = "KryonGL Core Test";
    info.backend = kryongl::Backend::Null;

    const auto result = kryongl::CreateInstance(info, instance);
    if (result != kryongl::Result::Success) {
        std::cerr << "CreateInstance failed: " << kryongl::ToString(result) << '\n';
        return 1;
    }

    if (!instance.IsInitialized()) {
        std::cerr << "Instance was not initialized\n";
        return 1;
    }

    if (instance.GetBackend() != kryongl::Backend::Null) {
        std::cerr << "Unexpected backend selected\n";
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
