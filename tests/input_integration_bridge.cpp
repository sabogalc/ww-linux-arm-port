// SPDX-License-Identifier: GPL-3.0-only
// Test adapter only. All input setup, repair, attachment, SDL sampling and
// GameCube conversion call the unmodified production translation units.
#include "controller_mapping.hpp"
#include "face_buttons.hpp"
#include "gcrt/pad_layout.hpp"
#include "starlet/host/controllers.hpp"
#include <exception>
#include <string>
namespace {
std::string messages;
void collect(const char* line) { messages += line; messages += '\n'; }
}
extern "C" {
void ww_test_clear_log() { messages.clear(); }
const char* ww_test_log() { return messages.c_str(); }
int ww_test_prepare() {
    try { ww::prepare_controller_mappings(); return 0; }
    catch (const std::exception& error) { collect(error.what()); return -1; }
}
void* ww_test_create() {
    try { return new starlet::host::Controllers(1, collect, ww::configure_controller); }
    catch (const std::exception& error) { collect(error.what()); return nullptr; }
}
void ww_test_destroy(void* handle) { delete static_cast<starlet::host::Controllers*>(handle); }
int ww_test_sample(void* handle, int* values) {
    if (!handle || !values) return -1;
    try {
        auto& controllers = *static_cast<starlet::host::Controllers*>(handle);
        controllers.update();
        const auto pad = controllers.state(0);
        values[0] = pad.left_x; values[1] = pad.left_y;
        values[2] = pad.right_x; values[3] = pad.right_y;
        values[4] = pad.buttons; values[5] = pad.right_stick_bound;
        values[6] = pad.connected;
        const auto layout = gcrt::frontend_pad_mapping(ww::face_buttons_by_name());
        const auto gc = starlet::host::to_gamecube(pad, layout);
        values[7] = gc.substick_x; values[8] = gc.substick_y;
        values[9] = gc.buttons; values[10] = gc.trigger_left; values[11] = gc.trigger_right;
        values[12] = gc.stick_x; values[13] = gc.stick_y;
        return 0;
    } catch (const std::exception& error) { collect(error.what()); return -1; }
}
}
