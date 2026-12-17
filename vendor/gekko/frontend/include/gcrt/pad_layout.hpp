// SPDX-License-Identifier: GPL-3.0-only
// WW r2.3 (2026-12-16): extracted from Gekko's frontend Pads::mapping.
// Keep a single production definition shared by the frontend and input tests.
#pragma once
#include "starlet/host/pad.hpp"
namespace gcrt {
// false retains Gekko's GameCube-position layout for other applications.
// true follows SDL logical A/B/X/Y names; it does not guess printed labels.
inline starlet::host::GameCubeMapping frontend_pad_mapping(bool face_buttons_by_name = false) {
    using starlet::host::bit;
    using starlet::host::Input;
    starlet::host::GameCubeMapping m;
    m.a = bit(Input::south);
    m.b = bit(face_buttons_by_name ? Input::east : Input::west);
    m.x = bit(face_buttons_by_name ? Input::west : Input::east);
    m.y = bit(Input::north);
    m.start = bit(Input::start);
    m.z = bit(Input::right_shoulder);
    m.up = bit(Input::dpad_up);
    m.down = bit(Input::dpad_down);
    m.left = bit(Input::dpad_left);
    m.right = bit(Input::dpad_right);
    m.l = bit(Input::left_shoulder) | bit(Input::left_trigger);
    m.r = bit(Input::right_trigger);
    m.trigger_threshold = 24000;
    m.trigger_left = {true, true};
    m.trigger_right = {true, false};
    m.main_stick = {starlet::host::StickResponse::Shape::axial, 3932, false, 32768.f, false, 100};
    m.c_stick = m.main_stick;
    return m;
}
} // namespace gcrt
