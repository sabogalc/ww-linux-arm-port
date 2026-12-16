// SPDX-License-Identifier: GPL-3.0-only
// Real cpu.cpp timebase/SPR implementation, with controlled clock_gettime inputs.
#include "gcrt/host_clock.hpp"
#include "gcrt/runtime.hpp"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

namespace gcrt { Console console = Console::GameCube; }
namespace {
int checks = 0;
bool mock_clocks = true, fail_realtime = false;
std::int64_t wall_seconds = 0;
long wall_ns = 0;
std::uint64_t monotonic_ns = 123456789000ull;
void check(bool ok, const char* msg) {
    ++checks;
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::exit(1); }
}
void zone(const char* tz) { setenv("TZ", tz, 1); tzset(); }
void wall(int y, int mon, int day, int h=0, int m=0, int s=0) {
    std::tm tm{}; tm.tm_year=y-1900; tm.tm_mon=mon-1; tm.tm_mday=day;
    tm.tm_hour=h; tm.tm_min=m; tm.tm_sec=s; tm.tm_isdst=-1;
    wall_seconds = static_cast<std::int64_t>(mktime(&tm)); wall_ns = 0;
}
std::uint64_t spr_time() {
    // Same high/low/high retry as OSGetTime, via the actual runtime SPR helpers.
    std::uint32_t a,b,c;
    do { a=gc_mftb(269); b=gc_mftb(268); c=gc_mftb(269); } while(a!=c);
    return (std::uint64_t(a)<<32)|b;
}
}
extern "C" int __real_clock_gettime(clockid_t, timespec*);
extern "C" int __wrap_clock_gettime(clockid_t id, timespec* t) {
    if (!mock_clocks) return __real_clock_gettime(id,t);
    if (id==CLOCK_REALTIME) {
        if (fail_realtime) { errno=EIO; return -1; }
        t->tv_sec=wall_seconds; t->tv_nsec=wall_ns; return 0;
    }
    if (id==CLOCK_MONOTONIC) {
        t->tv_sec=monotonic_ns/1000000000; t->tv_nsec=monotonic_ns%1000000000; return 0;
    }
    return __real_clock_gettime(id,t);
}
int main() {
    using namespace gcrt;
    using namespace gcrt::host_clock;
    const char* old_tz=std::getenv("TZ"); const bool had_tz=old_tz!=nullptr;
    const std::string saved_tz=old_tz ? old_tz : "";
    std::uint32_t value=123;
    check(local_rtc_seconds(kUnixEpoch,0,value)&&value==0,"epoch");
    check(local_rtc_seconds(kUnixEpoch+1,0,value)&&value==1,"one second");
    check(local_rtc_seconds(kUnixEpoch+18000,-18000,value)&&value==0,"western local epoch");
    check(local_rtc_seconds(kUnixEpoch-20700,20700,value)&&value==0,"fractional-hour eastern epoch");
    check(!local_rtc_seconds(kUnixEpoch-1,0,value)&&value==0,"pre-epoch fails safely");
    check(!local_rtc_seconds(0,0,value),"unset Unix clock");
    check(local_rtc_seconds(kUnixEpoch+kMaxRtcSeconds,0,value)&&value==0xffffffffu,"last RTC second");
    check(!local_rtc_seconds(kUnixEpoch+kMaxRtcSeconds+1,0,value),"RTC overflow rejected");
    check(!local_rtc_seconds(std::numeric_limits<std::int64_t>::min(),0,value),"signed minimum");
    check(!local_rtc_seconds(std::numeric_limits<std::int64_t>::max(),0,value),"signed maximum");
    check(!local_rtc_seconds(kUnixEpoch,std::numeric_limits<std::int64_t>::min(),value),"invalid offset minimum");
    check(!local_rtc_seconds(kUnixEpoch,std::numeric_limits<std::int64_t>::max(),value),"invalid offset maximum");

    zone("UTC0"); wall(2026,12,16,13,45,12); wall_ns=500000000;
    auto stamp=read();
    check(stamp.valid && stamp.local.tm_year==126,"host date read");
    check(stamp.ticks()==std::uint64_t(stamp.seconds)*40500000+20250000,"fractional ticks");
    Program empty{};
    console=Console::GameCube; virtual_time=false;
    cpu_init(empty);
    check(timebase()==stamp.ticks(),"production cpu_init seeds wall date (R2.1 regression)");
    check(spr_time()==stamp.ticks(),"production mftb path matches calendar");
    check(gc_mfspr(nullptr,268)==std::uint32_t(stamp.ticks()),"mfspr low timebase");
    check(gc_mfspr(nullptr,269)==std::uint32_t(stamp.ticks()>>32),"mfspr high timebase");
    const auto tb=timebase(), mono=now_ns();
    monotonic_ns+=5000000000ull;
    check(timebase()-tb==5*40500000ull,"elapsed seconds advance at 40.5 MHz");
    check(now_ns()-mono==5000000000ull,"event clock remains monotonic");
    wall_seconds-=86400;
    check(timebase()==tb+5*40500000ull,"host-clock change does not jump guest timers mid-session");
    cpu_init(empty);
    check(timebase()==read().ticks(),"next launch resamples changed host clock");

    zone("EST5EDT,M3.2.0/2,M11.1.0/2"); wall(2026,1,2,0,30);
    check(read().local.tm_gmtoff==-18000,"winter timezone");
    auto winter=read(); zone("UTC0");
    check(read().seconds-winter.seconds==18000,"local date not UTC (winter)");
    zone("EST5EDT,M3.2.0/2,M11.1.0/2"); wall(2026,7,2,0,30);
    check(read().local.tm_gmtoff==-14400,"summer DST");
    auto summer=read(); zone("UTC0");
    check(read().seconds-summer.seconds==14400,"local date not UTC (summer)");
    wall(2024,2,29,23,59,59); auto leap=read(); wall(2024,3,1);
    check(read().seconds==leap.seconds+1,"leap day boundary");
    wall(2038,1,20); check(read().valid,"post-2038 on 64-bit host");
    wall(1999,12,31,23,59,59);check(!read().valid,"pre-2000 host rejected");
    cpu_init(empty);check(timebase()==0,"invalid clock uses epoch without wrap");
    wall(2026,12,16);fail_realtime=true;
    check(!read().valid,"system clock failure");
    cpu_init(empty);check(timebase()==0,"clock failure fallback"); fail_realtime=false;
    wall_ns=-1;check(!read().valid,"negative fractional value rejected");
    wall_ns=1000000000;check(!read().valid,"large fractional value rejected");wall_ns=0;
    virtual_time=true;cpu_init(empty);check(timebase()==0,"virtual-time origin unchanged");
    virtual_time=false;console=Console::Wii;cpu_init(empty);check(timebase()==0,"Wii origin unchanged");
    console=Console::GameCube;mock_clocks=false;
    auto before=read();cpu_init(empty);auto observed=timebase();auto after=read();
    check(before.valid&&after.valid&&observed>=before.ticks()&&observed<=after.ticks(),"actual host clock integration");
    if(had_tz)setenv("TZ",saved_tz.c_str(),1);else unsetenv("TZ");tzset();
    std::printf("clock-tests: %d checks passed (production cpu.cpp, mock-clock and real-clock runs)\n",checks);
    return 0;
}
