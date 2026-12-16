// SPDX-License-Identifier: GPL-3.0-only
#include "controller_mapping.hpp"
#include <cstdio>
#include <stdexcept>
#include <string>
using ww::plan_controller;
static int checks=0;
static void check(bool b,const char* s) { ++checks; if(!b) throw std::runtime_error(s); }
int main() {
  const std::string guid="19009b4d4b4800000111000000010000";
  const std::string m=guid+",Any controller,leftx:a0,lefty:a1,lefttrigger:b6,righttrigger:b7,rightstick:b12,a:b1,b:b0,platform:Linux,";
  try {
    auto p=plan_controller(m,4,{});check(p.changed,"auto repaired");
    check(p.mapping==m+"rightx:a2,righty:a3,","only added camera axes");
    check(!plan_controller(p.mapping,4,{}).changed,"idempotent");
    check(!plan_controller(m,2,{}).changed,"single stick untouched");
    check(!plan_controller(m,6,{}).changed,"six axes ambiguous");
    auto altered=m;altered.replace(altered.find("lefttrigger:b6"),14,"lefttrigger:a2");
    check(!plan_controller(altered,4,{}).changed,"analog trigger not stolen");
    check(!plan_controller(m+"back:+a2,",4,{}).changed,"half-axis button not stolen");
    check(!plan_controller(m+"misc:a3~,",4,{}).changed,"inverted-axis control not stolen");
    check(!plan_controller(m+"rightx:a3~,righty:a2,",4,{}).changed,"existing swapped inverted mapping retained");
    p=plan_controller(m+"rightx:a2~,",4,{});check(p.mapping.find("rightx:a2~,")!=std::string::npos,"inversion kept");
    check(p.mapping.find("righty:a3,")!=std::string::npos,"partial mapping repaired");
    check(!plan_controller(m+"rightx:a3,",4,{}).changed,"ambiguous partial mapping not duplicated");
    check(plan_controller(m+"rightx:,righty:,",4,{}).changed,"empty placeholders repaired");
    ww::ControllerOptions o; o.rightx="a4";o.righty="a5~";
    p=plan_controller(m,6,o);check(p.changed,"explicit six axis mapping");
    check(p.mapping.find("righty:a5~,")!=std::string::npos,"explicit inversion");
    o.guid=std::string(32,'0');check(!plan_controller(m,6,o).changed,"GUID isolation");
    o.guid=guid;o.profile="system";check(!plan_controller(m,6,o).changed,"system opt out");
    o={};o.rightx="a0";
    bool threw=false;try{plan_controller(m,4,o);}catch(const std::invalid_argument&){threw=true;}
    check(threw,"explicit conflicting axis rejected");
    for(const auto& bad:{"a99","-a2","a2x","$(x)","a","a002"}) {
      o={};o.rightx=bad;threw=false;try{plan_controller(m,4,o);}catch(const std::invalid_argument&){threw=true;}
      check(threw,"invalid axis rejected");
    }
    o={};o.rightx="a2";o.righty="a2";threw=false;
    try{plan_controller(m,4,o);}catch(const std::invalid_argument&){threw=true;}
    check(threw,"same camera axes rejected");
    o={};o.guid="bad";threw=false;try{plan_controller(m,4,o);}catch(const std::invalid_argument&){threw=true;}
    check(threw,"invalid GUID rejected");
    auto other=m;other.replace(0,32,"03000000aaaa0000bbbb000001000000");
    check(plan_controller(other,4,{}).changed,"not restricted to vendor or GUID");
    std::printf("controller mapping: %d checks passed\n",checks);return 0;
  } catch(const std::exception& e) { std::fprintf(stderr,"controller test failed: %s\n",e.what());return 1; }
}
