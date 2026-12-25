#include "ThreeMFEncoder.h"

#include "prtx/ExtensionManager.h"

#include <exception>
#include <iostream>

#ifdef _WIN32
#define ENC3MF_EXPORT __declspec(dllexport)
#else
#define ENC3MF_EXPORT __attribute__((visibility("default")))
#endif

extern "C" {

ENC3MF_EXPORT void registerExtensionFactories(prtx::ExtensionManager* manager) {
    try {
        manager->addFactory(ThreeMFEncoderFactory::instance());
    } catch (const std::exception& e) {
        std::cerr << "Could not register the 3MF encoder: " << e.what() << '\n';
    } catch (...) {
        std::cerr << "Could not register the 3MF encoder: unknown error\n";
    }
}

ENC3MF_EXPORT void unregisterExtensionFactories(prtx::ExtensionManager*) {}

ENC3MF_EXPORT int getVersionMajor() {
    return PRT_VERSION_MAJOR;
}

ENC3MF_EXPORT int getVersionMinor() {
    return PRT_VERSION_MINOR;
}

} // extern "C"
