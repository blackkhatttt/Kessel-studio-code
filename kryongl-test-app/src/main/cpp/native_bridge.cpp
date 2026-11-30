#include <jni.h>
#include <kryongl/kryongl.hpp>

#include <sstream>
#include <string>

extern "C"
JNIEXPORT jstring JNICALL
Java_com_kryongl_testapp_NativeBridge_runDiagnostics(JNIEnv* env, jobject) {
    kryongl::Instance instance;
    kryongl::InstanceCreateInfo createInfo{};
    createInfo.application.name = "KryonGL Android Test Lab";
    createInfo.backend = kryongl::Backend::Vulkan;

    const kryongl::Result result = kryongl::CreateInstance(createInfo, instance);
    std::ostringstream report;
    report << "KryonGL " << kryongl::VersionMajor << '.'
           << kryongl::VersionMinor << '.' << kryongl::VersionPatch << "\n";
    report << "Backend: Vulkan\n";
    report << "Initialization: " << kryongl::ToString(result) << "\n";

    if (result == kryongl::Result::Success && instance.IsInitialized()) {
        const std::uint32_t count = instance.GetPhysicalDeviceCount();
        report << "Detected GPUs: " << count << "\n";
        for (std::uint32_t i = 0; i < count; ++i) {
            report << "GPU " << (i + 1) << ": "
                   << instance.GetPhysicalDeviceName(i) << "\n";
        }
        report << "Vulkan instance created and physical devices enumerated.";
    } else {
        report << "Vulkan could not initialize on this device. "
                  "Check Android Vulkan support and system drivers.";
    }

    const std::string output = report.str();
    return env->NewStringUTF(output.c_str());
}
