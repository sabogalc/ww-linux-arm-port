// SPDX-License-Identifier: GPL-3.0-only
#include "ww_menu.hpp"
#include <starlet/host/pad.hpp>
#include <cstdlib>
extern "C" {
void test_menu_init(const char* path, int enabled) {
    setenv("WW_MENU",enabled?"1":"0",1);
    setenv("WW_MENU_HOTKEY","select",1);
    ww::menu::initialize(true,1,path);
}
void test_menu_button(unsigned button) {
    ww::menu::input(0,0);
    ww::menu::input(button,0);
    ww::menu::input(0,0);
}
unsigned test_menu_select(){return starlet::host::bit(starlet::host::Input::back);}
unsigned test_menu_down(){return starlet::host::bit(starlet::host::Input::dpad_down);}
unsigned test_menu_ok(){return starlet::host::bit(starlet::host::Input::south);}
int test_menu_enabled(){return ww::menu::enabled();}
void test_menu_draw(){ww::menu::draw(640,480);}
}
