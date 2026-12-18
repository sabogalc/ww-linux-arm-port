// SPDX-License-Identifier: GPL-3.0-only
#include "ww_menu.hpp"
#include <starlet/host/pad.hpp>
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
namespace ww::menu {
namespace {
using starlet::host::Input;
using starlet::host::bit;
constexpr auto back=bit(Input::back), guide=bit(Input::guide), r3=bit(Input::right_stick);
std::mutex mutex;
Model model;
std::atomic<bool> active{false};
int integer(const std::string& value, int lo, int hi) {
    if(value.empty() || value.size()>3 || value.find_first_not_of("0123456789")!=std::string::npos) return -1;
    const int n=std::stoi(value); return n<lo || n>hi ? -1 : n;
}
}
void Model::configure(bool enabled, Hotkey hotkey, const Settings& defaults, std::string path) {
    *this=Model{}; enabled_=enabled; hotkey_=hotkey; settings_=defaults; path_=std::move(path);
    settings_.volume=std::clamp(settings_.volume,0,100);
    if(settings_.render_divisor!=2) settings_.render_divisor=1;
    if(enabled_) load();
}
bool Model::load() {
    std::ifstream file(path_);
    if(!file) return false;
    std::string line; Settings next=settings_; bool invalid=false;
    unsigned lines=0;
    while(std::getline(file,line)) {
        if(++lines>64 || line.size()>128) { invalid=true; break; }
        if(!line.empty() && line.back()=='\r') line.pop_back();
        if(line.empty() || line[0]=='#') continue;
        const auto at=line.find('=');
        if(at==std::string::npos) { invalid=true; break; }
        const auto key=line.substr(0,at),value=line.substr(at+1);
        if(key=="volume") {const int n=integer(value,0,100); if(n<0) {invalid=true;break;} next.volume=n;}
        else if(key=="invert_x" || key=="invert_y" || key=="labels") {
            const int n=integer(value,0,1); if(n<0) {invalid=true;break;}
            if(key=="invert_x")next.invert_x=n;else if(key=="invert_y")next.invert_y=n;else next.labels=n;
        } else if(key=="render_divisor") {
            const int n=integer(value,1,2);if(n<0){invalid=true;break;}next.render_divisor=unsigned(n);
        } else if(key!="format" || value!="1") {invalid=true;break;}
    }
    if(file.bad())invalid=true;
    if(invalid) {status_="INVALID MENU.CFG - USING DEFAULTS";std::fprintf(stderr,"WW menu: invalid settings file; using options.conf defaults\n");return false;}
    settings_=next;return true;
}
bool Model::save() {
    if(!dirty_)return true;
    std::error_code ec;
    const std::filesystem::path path(path_);
    if(!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path(),ec);
    if(ec || path_.empty()) {status_="SETTINGS SAVE FAILED";return false;}
    std::ostringstream text;
    text<<"# WW menu; no game data. Resolution takes effect next launch.\nformat=1\nvolume="<<settings_.volume
        <<"\ninvert_x="<<settings_.invert_x<<"\ninvert_y="<<settings_.invert_y<<"\nlabels="<<settings_.labels
        <<"\nrender_divisor="<<settings_.render_divisor<<'\n';
    const std::string bytes=text.str();
    // O_EXCL prevents following an attacker/pre-existing temporary symlink.
    std::string temp=path_+".tmp-XXXXXX"; std::vector<char> name(temp.begin(),temp.end());name.push_back(0);
    int fd=mkstemp(name.data());if(fd<0){status_="SETTINGS SAVE FAILED";return false;}
    bool ok=true;std::size_t n=0;
    while(n<bytes.size()) {const auto done=::write(fd,bytes.data()+n,bytes.size()-n);if(done<0&&errno==EINTR)continue;if(done<=0){ok=false;break;}n+=std::size_t(done);}
    if(ok && fsync(fd)!=0)ok=false;
    if(::close(fd)!=0)ok=false;
    if(ok && std::rename(name.data(),path_.c_str())!=0)ok=false;
    if(!ok) {unlink(name.data());status_="SETTINGS SAVE FAILED";std::fprintf(stderr,"WW menu: cannot save %s\n",path_.c_str());return false;}
    dirty_=false; status_.clear();return true;
}
void Model::close() {
    save(); // A read-only card must not trap the player inside the menu. Error remains in log/status.
    page_=Page::closed;selected_=0;draining_=true;
}
void Model::change(int direction) {
    if(selected_==0)settings_.volume=std::clamp(settings_.volume+direction*10,0,100);
    else if(selected_==1)settings_.invert_x=!settings_.invert_x;
    else if(selected_==2)settings_.invert_y=!settings_.invert_y;
    else if(selected_==3)settings_.labels=!settings_.labels;
    else if(selected_==4)settings_.render_divisor=settings_.render_divisor==1?2:1;
    else return;
    dirty_=true;status_.clear();
}
bool Model::input(std::uint32_t buttons,unsigned keys) {
    const auto pressed=buttons & ~old_buttons_;const auto k=keys & ~old_keys_;
    const bool f1_open=(k&f1)!=0;
    const bool combo=hotkey_==Hotkey::select ? (pressed&back)!=0 :
        hotkey_==Hotkey::select_r3 ? (buttons&(back|r3))==(back|r3) && (pressed&(back|r3)) :
        hotkey_==Hotkey::guide_select ? (buttons&(back|guide))==(back|guide) && (pressed&(back|guide)) : false;
    old_buttons_=buttons;old_keys_=keys;
    if(!enabled_)return false;
    if(draining_) {if(!buttons && !keys)draining_=false;return true;}
    if(page_==Page::closed) {
        if(combo || f1_open){page_=Page::main;selected_=0;return true;}
        return false;
    }
    if(combo || f1_open){close();return true;}
    const bool a=(pressed&bit(Input::south)) || (k&accept), b=(pressed&bit(Input::east)) || (k&cancel);
    const bool u=(pressed&bit(Input::dpad_up)) || (k&up), d=(pressed&bit(Input::dpad_down)) || (k&down);
    const bool l=(pressed&bit(Input::dpad_left)) || (k&left), r=(pressed&bit(Input::dpad_right)) || (k&right);
    if(b){if(page_==Page::main)close();else {page_=Page::main;selected_=0;}return true;}
    const unsigned count=page_==Page::main?4:page_==Page::settings?6:2;
    if(u)selected_=(selected_+count-1)%count;
    if(d)selected_=(selected_+1)%count;
    if(page_==Page::settings) {
        if(selected_==5 && a){page_=Page::main;selected_=0;}
        else if(l || r || a)change(l?-1:1);
    } else if(page_==Page::main && a) {
        if(selected_==0)close();
        else if(selected_==1){page_=Page::settings;selected_=0;}
        else {page_=selected_==2?Page::confirm_restart:Page::confirm_quit;selected_=0;}
    } else if(page_!=Page::main && page_!=Page::settings && a) {
        if(selected_==0){page_=Page::main;selected_=0;}
        else { save(); action_=page_==Page::confirm_restart?Action::restart:Action::quit; }
    }
    return true;
}
View Model::view() const {
    View v;v.visible=enabled_&&page_!=Page::closed;v.selected=selected_;v.status=status_;
    if(!v.visible)return v;
    if(page_==Page::main){v.title="WIND WAKER - PORT MENU";v.rows={"RESUME","SETTINGS","RESTART GAME","QUIT TO PORTS"};}
    else if(page_==Page::settings) {
        v.title="SETTINGS";v.rows={"VOLUME: "+std::to_string(settings_.volume)+"%",
          std::string("INVERT CAMERA X: ")+(settings_.invert_x?"ON":"OFF"),
          std::string("INVERT CAMERA Y: ")+(settings_.invert_y?"ON":"OFF"),
          std::string("FACE BUTTONS: ")+(settings_.labels?"LABELS":"GAMECUBE"),
          std::string("NEXT BOOT RESOLUTION: ")+(settings_.render_divisor==1?"FULL":"HALF"),"BACK"};
    } else {v.title=page_==Page::confirm_restart?"RESTART GAME?":"QUIT TO PORTS?";v.rows={"CANCEL","CONFIRM - UNSAVED PROGRESS LOST"};}
    return v;
}
Action Model::take_action(){const Action a=action_;action_=Action::none;return a;}
void initialize(bool labels,unsigned divisor,const std::string& path) {
    const char* e=std::getenv("WW_MENU");
    if(e && std::strcmp(e,"0") && std::strcmp(e,"1"))throw std::invalid_argument("invalid WW_MENU");
    const bool enabled=!e || std::strcmp(e,"1")==0;
    const char* h=std::getenv("WW_MENU_HOTKEY");const std::string hotkey=h?h:"select";
    Hotkey key=Hotkey::select;
    if(hotkey=="select-r3")key=Hotkey::select_r3;else if(hotkey=="guide-select")key=Hotkey::guide_select;
    else if(hotkey=="f1")key=Hotkey::keyboard;else if(hotkey!="select")throw std::invalid_argument("invalid WW_MENU_HOTKEY");
    std::lock_guard<std::mutex> lock(mutex);Settings defaults;defaults.labels=labels;defaults.render_divisor=divisor;
    model.configure(enabled,key,defaults,path);active.store(enabled);
    std::printf("WW menu: %s; hotkey %s / F1; gameplay is NOT paused by this experimental menu\n",enabled?"enabled":"disabled",hotkey.c_str());
}
bool enabled() noexcept {return active.load(std::memory_order_relaxed);}
bool input(std::uint32_t buttons,unsigned keys){std::lock_guard<std::mutex> lock(mutex);return model.input(buttons,keys);}
Settings settings(){std::lock_guard<std::mutex> lock(mutex);return model.settings();}
View view(){std::lock_guard<std::mutex> lock(mutex);return model.view();}
Action take_action(){if(!enabled())return Action::none;std::lock_guard<std::mutex> lock(mutex);return model.take_action();}
void scale_audio(const std::int16_t* in,std::int16_t* out,std::size_t n,int percent){percent=std::clamp(percent,0,100);for(std::size_t i=0;i<n;++i)out[i]=static_cast<std::int16_t>((int(in[i])*percent)/100);}
}
