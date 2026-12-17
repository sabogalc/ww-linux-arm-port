// SPDX-License-Identifier: GPL-3.0-only
// Production SDL-name -> GC mapping. No SDL/GPU/game is required by this test.
#include "face_buttons.hpp"
#include "gcrt/pad_layout.hpp"
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

int main() {
    using namespace starlet::host;
    unsigned checks = 0, errors = 0;
    const auto check = [&](bool ok, const char* label) {
        ++checks;
        if (!ok) { ++errors; std::fprintf(stderr, "FAIL: %s\n", label); }
    };
    unsetenv("WW_FACE_BUTTONS");
    check(ww::face_buttons_by_name(), "old options default to labels");
    setenv("WW_FACE_BUTTONS", "labels", 1);
    check(ww::face_buttons_by_name(), "labels selected");
    setenv("WW_FACE_BUTTONS", "gamecube", 1);
    check(!ww::face_buttons_by_name(), "legacy selected");
    setenv("WW_FACE_BUTTONS", "", 1);
    check(ww::face_buttons_by_name(), "empty direct environment defaults to labels");
    setenv("WW_FACE_BUTTONS", "unknown", 1);
    try { (void)ww::face_buttons_by_name(); check(false, "invalid option throws"); }
    catch (const std::invalid_argument&) { check(true, "invalid option throws"); }
    unsetenv("WW_FACE_BUTTONS");

    const auto labels = gcrt::frontend_pad_mapping(true);
    const auto legacy = gcrt::frontend_pad_mapping(false);
    const Input inputs[] = {Input::south, Input::east, Input::west, Input::north};
    const unsigned expected[] = {pad_button::a, pad_button::b, pad_button::x, pad_button::y};
    const unsigned old[] = {pad_button::a, pad_button::x, pad_button::b, pad_button::y};
    // All 16 combinations, including neutral and simultaneous presses.
    for (unsigned combo = 0; combo < 16; ++combo) {
        Gamepad pad; pad.connected = true;
        unsigned bits = 0, old_bits = 0;
        for (unsigned i = 0; i < 4; ++i) if (combo & (1u << i)) {
            pad.buttons |= bit(inputs[i]); bits |= expected[i]; old_bits |= old[i];
        }
        check(to_gamecube(pad, labels).buttons == bits, "SDL-name face combination");
        check(to_gamecube(pad, legacy).buttons == old_bits, "legacy face combination");
    }
    // Non-face controls and both sticks must be identical in either mode.
    for (unsigned i = unsigned(Input::back); i <= unsigned(Input::right_trigger); ++i) {
        Gamepad pad; pad.connected = true; pad.buttons = bit(Input(i));
        pad.left_x = 14000; pad.left_y = -15000; pad.right_x = 26000; pad.right_y = -23000;
        if (i == unsigned(Input::left_trigger)) pad.left_trigger = 32767;
        if (i == unsigned(Input::right_trigger)) pad.right_trigger = 32767;
        auto a = to_gamecube(pad, labels), b = to_gamecube(pad, legacy);
        check(a.buttons == b.buttons, "non-face buttons unchanged");
        check(a.trigger_left == b.trigger_left && a.trigger_right == b.trigger_right, "triggers unchanged");
        check(a.stick_x == b.stick_x && a.stick_y == b.stick_y &&
              a.substick_x == b.substick_x && a.substick_y == b.substick_y, "both sticks unchanged");
    }
    check(labels.a == legacy.a && labels.y == legacy.y, "A and Y unchanged");
    check(labels.b == legacy.x && labels.x == legacy.b, "only B/X exchange");
    std::printf("Face-button mapping: %u checks, %u failures\n", checks, errors);
    return errors ? 1 : 0;
}
