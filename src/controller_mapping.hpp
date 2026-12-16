// SPDX-License-Identifier: GPL-3.0-only
// WW PortMaster controller policy, 2026-12-15. No SDL/device dependencies here.
#pragma once
#include <string>
namespace ww {
struct ControllerOptions {
    std::string profile = "auto"; // auto or system
    std::string rightx = "auto", righty = "auto"; // aN, aN~, or auto
    std::string guid; // empty: active controller; otherwise exact SDL GUID
};
struct ControllerPlan {
    std::string mapping;
    std::string message;
    bool changed = false;
};
// Changes camera axes only. Existing axes and non-camera bindings are preserved
// unless an explicit per-axis override is requested. Throws on invalid options.
ControllerPlan plan_controller(const std::string& mapping, int raw_axes,
                               const ControllerOptions& options);
void prepare_controller_mappings();
// The frontend calls this on attach/reconnect, after SDL has opened the device.
// An empty return string means keep SDL's existing mapping.
std::string configure_controller(const char* mapping, int raw_axes);
}
