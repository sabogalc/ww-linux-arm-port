// SPDX-License-Identifier: GPL-3.0-only
// WW r2.4: a small optional host menu, independent of the controller mapping database.
#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
namespace ww::menu {
enum class Action { none, restart, quit };
enum class Hotkey { select, select_r3, guide_select, keyboard };
enum Key : unsigned { f1=1, up=2, down=4, left=8, right=16, accept=32, cancel=64 };
struct Settings {
    int volume=100;
    bool invert_x=false, invert_y=false, labels=true;
    unsigned render_divisor=1; // Applied only on process start; not a live EFB resize.
};
struct View {
    bool visible=false;
    std::string title, status;
    std::vector<std::string> rows;
    unsigned selected=0;
};
// Model has no SDL/GL dependency; the production adapter below serializes it.
class Model {
public:
    void configure(bool enabled, Hotkey hotkey, const Settings& defaults, std::string path);
    // buttons uses starlet::host::Input bit positions; keys uses Key above.
    // Return true while all guest input must be suppressed (including release drain).
    bool input(std::uint32_t buttons, unsigned keys);
    Settings settings() const { return settings_; }
    View view() const;
    Action take_action();
    bool load();
    bool save();
private:
    enum class Page { closed, main, settings, confirm_restart, confirm_quit } page_=Page::closed;
    bool enabled_=false, draining_=false, dirty_=false;
    Hotkey hotkey_=Hotkey::select;
    Settings settings_;
    std::string path_, status_;
    unsigned selected_=0, old_keys_=0;
    std::uint32_t old_buttons_=0;
    Action action_=Action::none;
    void close();
    void change(int direction);
};
// Initialize once before the renderer and guest start. Reads WW_MENU (default 0)
// and WW_MENU_HOTKEY; menu.cfg overrides only its own settings, not options.conf.
void initialize(bool face_labels, unsigned render_divisor, const std::string& path);
bool enabled() noexcept;
bool input(std::uint32_t buttons, unsigned keys);
Settings settings();
View view();
Action take_action();
// Pure sample conversion, used by the real audio path and unit tests.
void scale_audio(const std::int16_t* in, std::int16_t* out, std::size_t samples, int percent);
// Current context / GL thread only. Does nothing when the menu is closed.
void draw(int width, int height) noexcept;
}
