// SPDX-License-Identifier: GPL-3.0-only
// WW r2.3, 2026-12-16. Gameplay policy, independent of firmware/raw mappings.
#pragma once
#include <cstdlib>
#include <stdexcept>
#include <string_view>
namespace ww {
inline bool face_buttons_by_name() {
    const char* value = std::getenv("WW_FACE_BUTTONS");
    const std::string_view mode = value ? value : "";
    if (mode.empty() || mode == "labels") return true;
    if (mode == "gamecube") return false;
    throw std::invalid_argument("WW_FACE_BUTTONS must be labels or gamecube");
}
inline const char* face_button_description(bool by_name) {
    return by_name
        ? "WW input: face buttons labels; SDL A->GC A, B->GC B, X->GC X, Y->GC Y"
        : "WW input: face buttons gamecube (legacy); SDL A->GC A, B->GC X, X->GC B, Y->GC Y";
}
} // namespace ww
