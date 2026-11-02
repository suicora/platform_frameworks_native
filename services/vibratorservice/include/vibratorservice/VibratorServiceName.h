/*
 * SPDX-FileCopyrightText: MiraCLO
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ANDROID_OS_VIBRATOR_SERVICE_NAME_H
#define ANDROID_OS_VIBRATOR_SERVICE_NAME_H

#include <aidl/android/hardware/vibrator/IVibrator.h>
#include <android/binder_manager.h>

#include <time.h>

#include <string>
#include <vector>

namespace android {

namespace vibrator {

// Returns the name of the IVibrator HAL service to use: "default" when the device declares it,
// otherwise the only instance the device declares (some vendors register their single vibrator
// under an instance name of their own). Returns the "default" name when neither applies, so
// callers behave as before on devices without a vibrator.
inline std::string getVibratorServiceName() {
    using aidl::android::hardware::vibrator::IVibrator;
    auto defaultName = std::string(IVibrator::descriptor) + "/default";
    if (AServiceManager_isDeclared(defaultName.c_str())) {
        return defaultName;
    }
    std::vector<std::string> instances;
    AServiceManager_forEachDeclaredInstance(IVibrator::descriptor, &instances,
                                            [](const char* instance, void* context) {
                                                static_cast<std::vector<std::string>*>(context)
                                                        ->push_back(instance);
                                            });
    if (instances.size() == 1) {
        return std::string(IVibrator::descriptor) + "/" + instances[0];
    }
    return defaultName;
}

// Connects to the named IVibrator service. The default instance keeps the platform behavior
// (AServiceManager_waitForService). For any other declared instance the wait is bounded: a vendor
// that declares its instance but never registers it (crashed or missing HAL) must not block the
// caller, system_server among them, for ever.
inline ndk::SpAIBinder waitForVibratorService(const std::string& name) {
    using aidl::android::hardware::vibrator::IVibrator;
    if (name == std::string(IVibrator::descriptor) + "/default") {
        return ndk::SpAIBinder(AServiceManager_waitForService(name.c_str()));
    }
    constexpr int kTimeoutMs = 5000;
    constexpr int kPollMs = 50;
    for (int waited = 0; waited <= kTimeoutMs; waited += kPollMs) {
        ndk::SpAIBinder binder(AServiceManager_checkService(name.c_str()));
        if (binder.get() != nullptr) {
            return binder;
        }
        struct timespec ts = {0, kPollMs * 1000 * 1000};
        nanosleep(&ts, nullptr);
    }
    return ndk::SpAIBinder();
}

}; // namespace vibrator

}; // namespace android

#endif // ANDROID_OS_VIBRATOR_SERVICE_NAME_H
