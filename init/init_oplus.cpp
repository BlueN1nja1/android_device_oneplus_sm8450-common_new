/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/properties.h>
#include <android-base/strings.h>

#include <cstdlib>
#include <cstring>
#include <fs_mgr.h>
#include <string>

#define _REALLY_INCLUDE_SYS__SYSTEM_PROPERTIES_H_
#include <sys/_system_properties.h>

using android::base::GetProperty;
using android::base::ParseInt;
using android::base::ReadFileToString;
using android::base::Trim;

namespace {

    constexpr const char* kPartitionPrefixes[] = {
        "", "bootimage.", "system.", "system_ext.", "product.",
        "vendor.", "odm.", "vendor_dlkm.", "system_dlkm."
    };

    struct VariantProps {
        const char* region;
        const char* model;
        const char* name;
        const char* device;
        const char* fingerprint;
        const char* description;
    };

    constexpr VariantProps kVariantNE2211 = {
        "IN",
        "NE2211",
        "NE2211",
        "OP516FL1",
        "OnePlus/NE2211/OP516FL1:16/BP2A.250605.015/S.3c11fd8-181a3a9-17c6449:user/release-keys",
        "NE2211-user 16 BP2A.250605.015 S.3c11fd8-181a3a9-17c6449 release-keys",
    };

    constexpr VariantProps kVariantNE2213 = {
        "EU",
        "NE2213",
        "NE2213",
        "OP516FL1",
        "OnePlus/NE2213/OP516FL1:16/BP2A.250605.015/S.3c11fd8-181a3a9-17c6449:user/release-keys",
        "NE2213-user 16 BP2A.250605.015 S.3c11fd8-181a3a9-17c6449 release-keys",
    };

    [[maybe_unused]] constexpr VariantProps kVariantNE2213EEA = {
        "EU",
        "NE2213",
        "NE2213EEA",
        "OP516FL1",
        "OnePlus/NE2213EEA/OP516FL1:16/BP2A.250605.015/S.3c11fd8-181a3a9-17c6449:user/release-keys",
        "NE2213EEA-user 16 BP2A.250605.015 S.3c11fd8-181a3a9-17c6449 release-keys",
    };

    constexpr VariantProps kVariantNE2215 = {
        "NA",
        "NE2215",
        "NE2215",
        "OP516FL1",
        "OnePlus/NE2215/OP516FL1:15/AP3A.240617.008/S.20cabba_1-1:user/release-keys",
        "NE2215-user 15 AP3A.240617.008 S.20cabba_1-1 release-keys",
    };

    constexpr VariantProps kVariantNE2217 = {
        "NA",
        "NE2217",
        "NE2217",
        "OP516FL1",
        "OnePlus/NE2217/OP516FL1:15/AP3A.240617.008/S.22bc4ef_774b-3c4:user/release-keys",
        "NE2217-user 15 AP3A.240617.008 S.22bc4ef_774b-3c4 release-keys",
    };

    void OverrideProperty(const char* name, const char* value) {
        size_t valuelen = strlen(value);

        prop_info* pi = (prop_info*)__system_property_find(name);
        if (pi != nullptr) {
            __system_property_update(pi, value, valuelen);
        } else {
            __system_property_add(name, strlen(name), value, valuelen);
        }
    }

    void ApplyVariant(const VariantProps& v, const char* region_override = nullptr) {
        OverrideProperty("ro.boot.hardware.revision",
                         region_override != nullptr ? region_override : v.region);
        OverrideProperty("ro.build.description", v.description);

        for (const char* prefix : kPartitionPrefixes) {
            OverrideProperty((std::string("ro.product.") + prefix + "model").c_str(), v.model);
            OverrideProperty((std::string("ro.product.") + prefix + "name").c_str(), v.name);
            OverrideProperty((std::string("ro.product.") + prefix + "device").c_str(), v.device);
            OverrideProperty((std::string("ro.") + prefix + "build.fingerprint").c_str(), v.fingerprint);
        }
    }

    int GetOperatorOrRfVersion() {
        int val = 0;
        std::string buf;

        if (ParseInt(Trim(GetProperty("ro.boot.rf_version", "")), &val) && val > 0) {
            return val;
        }
        if (ReadFileToString("/proc/oplusVersion/operatorName", &buf) &&
            ParseInt(Trim(buf), &val) && val > 0) {
            return val;
            }
            if (ReadFileToString("/proc/oplusVersion/modemType", &buf) &&
                ParseInt(Trim(buf), &val) && val > 0) {
                return val;
                }
                return 0;
    }

}  // anonymous namespace

void vendor_process_bootenv() {
    std::string oplus_bootmode;
    std::string oplus_startupmode;
    if ((android::fs_mgr::GetKernelCmdline("oplusboot.mode", &oplus_bootmode) &&
        oplus_bootmode == "charger") ||
        (android::fs_mgr::GetKernelCmdline("oplusboot.startupmode", &oplus_startupmode) &&
        oplus_startupmode == "usb_charger") ||
        GetProperty("ro.boot.mode", "") == "charger" ||
        GetProperty("ro.boot.startupmode", "") == "usb_charger") {
        OverrideProperty("ro.boot.mode", "charger");
    OverrideProperty("ro.bootmode", "charger");
        }

        std::string prj_str = Trim(GetProperty("ro.boot.prjname", ""));
        if (prj_str.empty()) {
            ReadFileToString("/proc/oplusVersion/prjName", &prj_str);
            prj_str = Trim(prj_str);
        }

        int prj_hex = static_cast<int>(strtol(prj_str.c_str(), nullptr, 16));
        int op_ver = GetOperatorOrRfVersion();
        std::string multisim = Trim(GetProperty("ro.boot.radio.multisim.config", ""));

        switch (prj_hex) {
            case 0x20846:  // China (use GMS-certified Global NE2213 props, keep CN hw rev)
                ApplyVariant(kVariantNE2213, "CN");
                break;
            case 0x2084A:  // T-Mobile NA
                ApplyVariant(kVariantNE2217);
                break;
            case 0x20847:  // Shared by IN (NE2211), EU/GLO (NE2213), and NA (NE2215)
                if (op_ver == 3 || op_ver == 22 || op_ver == 32 || multisim == "ssss") {
                    ApplyVariant(kVariantNE2215);
                } else if (op_ver == 4 || op_ver == 13) {
                    ApplyVariant(kVariantNE2211);
                } else {
                    ApplyVariant(kVariantNE2213);
                }
                break;
            default:
                // Fallback if ro.boot.prjname wasn't populated yet on wly
                if (multisim == "ssss") {
                    ApplyVariant(kVariantNE2215);
                } else {
                    LOG(ERROR) << "Unexpected project: " << prj_str << " (op_ver=" << op_ver << ")";
                }
                break;
        }
}

void vendor_load_properties() {
    vendor_process_bootenv();
}
