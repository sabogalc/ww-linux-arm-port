// SPDX-License-Identifier: GPL-3.0-only
// WW PortMaster addition, 2026-12-16. Calendar origin for the GameCube CPU clock.
// Original implementation; no game/decompilation code is included here.
#pragma once
#include <cstdint>
#include <ctime>
#include <limits>

namespace gcrt::host_clock {
constexpr std::int64_t kUnixEpoch = 946684800; // 2000-01-01, expressed on the Unix scale
constexpr std::uint64_t kGameCubeTicksPerSecond = 40500000;
constexpr std::int64_t kMaxRtcSeconds = std::numeric_limits<std::uint32_t>::max();

// Local civil time, not UTC: GameCube calendars have no timezone of their own.
// Bounds are checked BEFORE arithmetic or casts, including unset pre-2000 clocks.
inline bool local_rtc_seconds(std::int64_t unix_seconds, std::int64_t utc_offset,
                              std::uint32_t& result) {
    result = 0;
    if (utc_offset < -86400 || utc_offset > 86400 ||
        unix_seconds < kUnixEpoch - 86400 ||
        unix_seconds > kUnixEpoch + kMaxRtcSeconds + 86400) return false;
    const auto local = unix_seconds + utc_offset - kUnixEpoch;
    if (local < 0 || local > kMaxRtcSeconds) return false;
    result = static_cast<std::uint32_t>(local);
    return true;
}
struct Sample {
    std::uint32_t seconds = 0;
    std::uint32_t nanoseconds = 0;
    std::tm local{};
    bool valid = false;
    const char* error = "host clock unavailable";
    std::uint64_t ticks() const {
        // Divide only the fractional part; seconds*nanos*frequency would overflow.
        return std::uint64_t(seconds) * kGameCubeTicksPerSecond +
               std::uint64_t(nanoseconds) * kGameCubeTicksPerSecond / 1000000000;
    }
};
inline Sample read() {
    Sample s;
    timespec now{};
    if (clock_gettime(CLOCK_REALTIME, &now) != 0) return s;
    if (now.tv_nsec < 0 || now.tv_nsec >= 1000000000) {
        s.error = "invalid host clock fractional seconds";
        return s;
    }
    if (!localtime_r(&now.tv_sec, &s.local)) {
        s.error = "cannot convert host time to local time";
        return s;
    }
    if (!local_rtc_seconds(static_cast<std::int64_t>(now.tv_sec),
                           static_cast<std::int64_t>(s.local.tm_gmtoff), s.seconds)) {
        s.error = "host local time is outside the GameCube RTC range (2000-2136)";
        return s;
    }
    s.nanoseconds = static_cast<std::uint32_t>(now.tv_nsec);
    s.valid = true;
    s.error = "";
    return s;
}
} // namespace gcrt::host_clock
