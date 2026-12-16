// SPDX-License-Identifier: GPL-3.0-only
// WW PortMaster controller policy, 2026-12-15.
#include "controller_mapping.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <utility>
#include <vector>
namespace ww {
namespace {
using Fields = std::vector<std::pair<std::string, std::string>>;
struct Mapping { std::string guid, name; Fields fields; };
std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool guid_valid(const std::string& s) {
    return s.size() == 32 && std::all_of(s.begin(), s.end(), [](unsigned char c){ return std::isxdigit(c); });
}
Mapping parse(const std::string& s) {
    const auto first=s.find(','), second=first==std::string::npos?first:s.find(',',first+1);
    if (s.size()>8192 || first==std::string::npos || second==std::string::npos ||
        !guid_valid(s.substr(0,first)) || second==first+1)
        throw std::invalid_argument("invalid SDL mapping header");
    Mapping m{s.substr(0,first), s.substr(first+1,second-first-1),{}};
    for (size_t p=second+1; p<s.size();) {
        const auto end=s.find(',',p); const auto item=s.substr(p,end==std::string::npos?end:end-p);
        const auto colon=item.find(':');
        if (!item.empty()) {
            if (colon==std::string::npos || colon==0) throw std::invalid_argument("invalid SDL mapping field");
            m.fields.emplace_back(item.substr(0,colon),item.substr(colon+1));
        }
        if (end==std::string::npos) break;
        p=end+1;
    }
    return m;
}
std::string field(const Mapping& m,const std::string& key) {
    std::string value;
    for (const auto& f:m.fields) if(f.first==key) value=f.second;
    return value;
}
int number(const std::string& s,size_t p,size_t e) {
    if(p==e || e-p>2) return -1;
    int n=0;
    for(;p<e;++p) { if(s[p]<'0'||s[p]>'9') return -1; n=n*10+s[p]-'0'; }
    return n;
}
// For conflict detection accept full/half/inverted SDL axis syntax.
int axis(const std::string& s) {
    size_t p=0,e=s.size();
    if(p<e && (s[p]=='+'||s[p]=='-')) ++p;
    if(p>=e || s[p++]!='a') return -1;
    if(e>p && s[e-1]=='~') --e;
    return number(s,p,e);
}
bool full_axis(const std::string& s) { return !s.empty() && s[0]=='a' && axis(s)>=0; }
bool button(const std::string& s) { return s.size()>1 && s[0]=='b' && number(s,1,s.size())>=0; }
void set(Mapping& m,const std::string& key,const std::string& value) {
    m.fields.erase(std::remove_if(m.fields.begin(),m.fields.end(),[&](const auto& f){return f.first==key;}),m.fields.end());
    m.fields.emplace_back(key,value);
}
bool used_except_camera(const Mapping& m,int n) {
    for(const auto& f:m.fields) if(f.first!="rightx" && f.first!="righty" && axis(f.second)==n) return true;
    return false;
}
std::string render(const Mapping& m) {
    std::string s=m.guid+","+m.name+",";
    for(const auto& f:m.fields) s+=f.first+":"+f.second+",";
    return s;
}
std::string env(const char* key,const char* fallback) { const char* s=std::getenv(key); return s&&*s?s:fallback; }
}
ControllerPlan plan_controller(const std::string& original,int raw_axes,const ControllerOptions& options) {
    ControllerPlan result{original,"unchanged",false};
    if (options.profile!="auto" && options.profile!="system") throw std::invalid_argument("controller profile must be auto or system");
    if (!options.guid.empty() && !guid_valid(options.guid)) throw std::invalid_argument("WW_CONTROLLER_GUID must be 32 hexadecimal digits");
    if(options.profile=="system") { result.message="system mapping retained; local repair disabled"; return result; }
    Mapping m=parse(original);
    if(!options.guid.empty() && lower(options.guid)!=lower(m.guid)) { result.message="not the selected controller GUID; unchanged"; return result; }
    if(raw_axes<0 || raw_axes>256) throw std::invalid_argument("invalid raw axis count");
    const bool explicit_x=options.rightx!="auto", explicit_y=options.righty!="auto";
    for(const auto& kv:Fields{{"rightx",options.rightx},{"righty",options.righty}}) {
        if(kv.second=="auto") continue;
        const int n=axis(kv.second);
        if(!full_axis(kv.second) || n>=raw_axes) throw std::invalid_argument(kv.first+" must name an existing full raw axis (aN or aN~)");
        if(used_except_camera(m,n)) throw std::invalid_argument(kv.first+" conflicts with a non-camera control; use a complete controllerdb.txt mapping instead");
        set(m,kv.first,kv.second);
    }
    std::string x=field(m,"rightx"), y=field(m,"righty");
    // Only infer a four-axis/two-stick topology with digital triggers. Four axes
    // alone is insufficient: two of them might be analogue triggers. All other
    // controls, including unusual/half-axis bindings, are checked for conflicts.
    const bool topology=raw_axes==4 && full_axis(field(m,"leftx")) && axis(field(m,"leftx"))==0 &&
        full_axis(field(m,"lefty")) && axis(field(m,"lefty"))==1 &&
        button(field(m,"lefttrigger")) && button(field(m,"righttrigger")) &&
        !used_except_camera(m,2) && !used_except_camera(m,3);
    bool automatic=false;
    if(topology) {
        if(x.empty() && !explicit_x && (y.empty() || axis(y)!=2)) { set(m,"rightx","a2"); x="a2"; automatic=true; }
        if(y.empty() && !explicit_y && (x.empty() || axis(x)!=3)) { set(m,"righty","a3"); y="a3"; automatic=true; }
    }
    if((explicit_x||explicit_y) && !x.empty() && !y.empty() && axis(x)==axis(y))
        throw std::invalid_argument("camera X and Y cannot use the same raw axis");
    if(!automatic && !explicit_x && !explicit_y) {
        result.message=(!x.empty()&&!y.empty())?"existing right-stick bindings retained":"right-stick mapping incomplete; ambiguous layout left unchanged (set WW_RIGHTX/WW_RIGHTY or controllerdb.txt)";
        return result;
    }
    result.mapping=render(m); result.changed=result.mapping!=original;
    result.message=std::string(explicit_x||explicit_y?"proposed explicit camera mapping":"four-axis digital-trigger layout; proposed missing camera axes")+
        ": rightx="+x+", righty="+y;
    return result;
}
std::string configure_controller(const char* mapping,int raw_axes) {
    try {
        ControllerOptions options{env("WW_CONTROLLER_PROFILE","auto"),env("WW_RIGHTX","auto"),env("WW_RIGHTY","auto"),env("WW_CONTROLLER_GUID","")};
        const auto p=plan_controller(mapping?mapping:"",raw_axes,options);
        std::printf("WW input: %d raw axes; %s\n",raw_axes,p.message.c_str());
        return p.changed?p.mapping:std::string{};
    } catch(const std::exception& e) {
        // A bad optional mapping must not terminate gameplay or steal other controls.
        std::fprintf(stderr,"WARNING: WW input mapping not changed: %s\n",e.what());
        return {};
    }
}
}
