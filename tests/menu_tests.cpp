// SPDX-License-Identifier: GPL-3.0-only
#include "ww_menu.hpp"
#include <starlet/host/pad.hpp>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
using namespace ww::menu;
using starlet::host::Input;
using starlet::host::bit;
namespace {int checks=0;void check(bool b,const char* message){++checks;if(!b){std::cerr<<"FAIL: "<<message<<'\n';std::exit(1);}}
void press(Model& m,Input i){m.input(0,0);m.input(bit(i),0);m.input(0,0);}
void move_down(Model& m){press(m,Input::dpad_down);}void ok(Model& m){press(m,Input::south);}
}
int main(int argc,char**argv){
 check(argc==2,"work directory argument");std::filesystem::path work=argv[1];std::filesystem::remove_all(work);std::filesystem::create_directories(work);
 const auto path=(work/"conf/menu.cfg").string();Settings defaults;Model m;
 m.configure(false,Hotkey::select,defaults,path);check(!m.input(bit(Input::back),f1),"disabled menu does not capture");check(!m.view().visible,"disabled invisible");
 m.configure(true,Hotkey::select,defaults,path);check(m.input(bit(Input::back),0),"select opens");check(m.view().rows.size()==4,"main has four entries");
 check(m.input(bit(Input::back),0)&&m.view().visible,"holding select does not close");
 m.input(0,0);m.input(bit(Input::back),0);check(!m.view().visible,"fresh select closes");
 check(m.input(bit(Input::back)|bit(Input::south),0),"held buttons drained");check(m.input(0,0),"release frame drained");check(!m.input(0,0),"drain clears");
 m.input(0,f1);m.input(0,0);check(m.view().visible,"F1 opens");move_down(m);ok(m);check(m.view().rows.size()==6,"settings page");
 press(m,Input::dpad_left);check(m.settings().volume==90,"volume decrement");
 for(int i=0;i<15;++i)press(m,Input::dpad_left);check(m.settings().volume==0,"volume lower clamp");
 for(int i=0;i<15;++i)press(m,Input::dpad_right);check(m.settings().volume==100,"volume upper clamp");
 move_down(m);ok(m);check(m.settings().invert_x,"invert X");move_down(m);ok(m);check(m.settings().invert_y,"invert Y");
 move_down(m);ok(m);check(!m.settings().labels,"legacy face choice");move_down(m);ok(m);check(m.settings().render_divisor==2,"half next boot");
 press(m,Input::east);ok(m);check(!m.view().visible,"resume closes menu");check(std::filesystem::is_regular_file(path),"atomic settings persisted");
 Model loaded;loaded.configure(true,Hotkey::select,defaults,path);check(loaded.settings().invert_x&&loaded.settings().invert_y&&!loaded.settings().labels&&loaded.settings().render_divisor==2,"roundtrip settings");
 loaded.input(bit(Input::back),0);loaded.input(0,0);move_down(loaded);move_down(loaded);ok(loaded);check(loaded.view().title=="RESTART GAME?"&&loaded.view().selected==0,"restart confirmation defaults cancel");
 check(loaded.take_action()==Action::none,"entering confirmation not action");ok(loaded);check(loaded.view().rows.size()==4,"default cancel works");
 move_down(loaded);move_down(loaded);ok(loaded);move_down(loaded);ok(loaded);check(loaded.take_action()==Action::restart,"confirmed restart");check(loaded.take_action()==Action::none,"action one shot");
 m.configure(true,Hotkey::select,defaults,path);press(m,Input::back);move_down(m);move_down(m);move_down(m);ok(m);move_down(m);ok(m);check(m.take_action()==Action::quit,"confirmed quit");
 for(auto key:{Hotkey::select_r3,Hotkey::guide_select}){
  m.configure(true,key,defaults,path);check(!m.input(bit(Input::back),0),"select alone not combo");const auto other=key==Hotkey::select_r3?Input::right_stick:Input::guide;
  check(m.input(bit(Input::back)|bit(other),0)&&m.view().visible,"combo opens");m.input(bit(Input::back)|bit(other),0);check(m.view().visible,"held combo no retrigger");
  m.configure(true,key,defaults,path);m.input(bit(other),0);m.input(bit(other)|bit(Input::back),0);check(m.view().visible,"reverse combo order");
 }
 m.configure(true,Hotkey::keyboard,defaults,path);check(!m.input(bit(Input::back),0),"keyboard only ignores select");m.input(0,f1);check(m.view().visible,"F1 works keyboard-only");m.input(0,0);m.input(0,cancel);check(!m.view().visible,"Escape closes");
 {std::ofstream f(path);f<<"format=1\nvolume=$(touch /tmp/not-a-command)\n";}
 m.configure(true,Hotkey::select,defaults,path);check(m.settings().volume==100,"invalid settings not executed or loaded");press(m,Input::back);check(!m.view().status.empty(),"invalid settings visible status");
 // Failure path must neither overwrite the original nor trap navigation.
 m.configure(true,Hotkey::select,defaults,"/proc/ww-impossible/menu.cfg");press(m,Input::back);move_down(m);ok(m);press(m,Input::dpad_left);press(m,Input::east);ok(m);check(!m.view().visible,"failed write does not trap menu");
 std::array<std::int16_t,5> in{-32768,-12345,0,12345,32767},out{};
 scale_audio(in.data(),out.data(),in.size(),100);check(out==in,"100 percent exact pass-through");scale_audio(in.data(),out.data(),in.size(),0);check(out==std::array<std::int16_t,5>{},"mute zeroes samples");
 scale_audio(in.data(),out.data(),in.size(),50);check(out[0]==-16384&&out[1]==-6172&&out[4]==16383,"signed scale safe at extremes");
 scale_audio(in.data(),out.data(),in.size(),999);check(out==in,"volume bounded");
 unsetenv("WW_MENU");unsetenv("WW_MENU_HOTKEY");
 initialize(true,1,(work/"fresh-menu.cfg").string());check(enabled(),"native default menu enabled");
 check(input(bit(Input::back),0)&&view().visible,"native default opens on Select alone");
 input(0,0);input(bit(Input::back),0);check(!view().visible,"native default Select closes");
 setenv("WW_MENU","0",1);initialize(true,1,(work/"fresh-menu.cfg").string());
 check(!enabled()&&!input(bit(Input::back),0),"explicit disable respected");
 unsetenv("WW_MENU");
 std::cout<<"menu-tests: "<<checks<<" checks passed (production menu/settings/audio policy)\n";
}
