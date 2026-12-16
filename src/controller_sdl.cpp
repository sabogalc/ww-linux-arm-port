// SPDX-License-Identifier: GPL-3.0-only
// WW PortMaster, 2026-12-15: keep firmware mappings editable within this process.
#include "controller_mapping.hpp"
#include <SDL.h>
#include <cstdio>
#include <stdexcept>
#include <string>
namespace ww {
void prepare_controller_mappings() {
    SDL_version version{};
    SDL_GetVersion(&version);
    std::printf("WW input: SDL runtime %u.%u.%u; controller reopen/verification r2.1\n",
                version.major, version.minor, version.patch);
    // SDL's environment mappings have USER priority; AddMapping uses lower API
    // priority and silently cannot replace them. Import the exact environment
    // at API priority, before any controllers are opened. Database files and
    // built-in maps still load normally. The firmware/global DB is never edited.
    const char* hint=SDL_GetHint(SDL_HINT_GAMECONTROLLERCONFIG);
    const std::string supplied=hint?hint:"";
    if(SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLERCONFIG,"",SDL_HINT_OVERRIDE)!=SDL_TRUE)
        throw std::runtime_error("cannot prepare SDL controller mapping priority");
    if(SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER)!=0)
        throw std::runtime_error(std::string("SDL controllers: ")+SDL_GetError());
    unsigned imported=0;
    for(size_t p=0;p<supplied.size();) {
        const auto end=supplied.find('\n',p);
        auto line=supplied.substr(p,end==std::string::npos?end:end-p);
        if(!line.empty() && line.back()=='\r') line.pop_back();
        if(!line.empty() && line.front()!='#') {
            if(SDL_GameControllerAddMapping(line.c_str())<0)
                std::fprintf(stderr,"WARNING: SDL rejected a supplied controller mapping: %s\n",SDL_GetError());
            else ++imported;
        }
        if(end==std::string::npos) break;
        p=end+1;
    }
    std::printf("WW input: imported %u supplied mapping(s) at editable process-local priority\n",imported);
}
}
