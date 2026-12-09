// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <limits>
#include "common/common_types.h"
#include "common/settings_enums.h"

namespace Core::Timing {

constexpr u32 CPU_CLOCK_BASE_MHZ = 1020;
constexpr u32 CPU_CLOCK_BOOST_MHZ = 1734;
constexpr u32 CPU_CLOCK_OVERCLOCK_MHZ = 2040;

constexpr u32 CpuClockTargetMhz(Settings::CpuClock clock) {
    switch (clock) {
    case Settings::CpuClock::Boost:
        return CPU_CLOCK_BOOST_MHZ;
    case Settings::CpuClock::Overclock:
        return CPU_CLOCK_OVERCLOCK_MHZ;
    default:
        return CPU_CLOCK_BASE_MHZ;
    }
}

/// Scales raw counter ticks into the time base exposed to the guest
/// (CNTPCT / svcGetSystemTick): fast_cpu_time clocks run the guest counter
/// faster than real time, and core-speed sync ties it to the speed limit.
[[nodiscard]] inline u64 ScaleTicksToGuest(u64 ticks, Settings::CpuClock clock,
                                           bool sync_core_speed, f64 speed_limit) {
    if (const u32 target = CpuClockTargetMhz(clock); target != CPU_CLOCK_BASE_MHZ) {
        ticks = ticks * target / CPU_CLOCK_BASE_MHZ;
    }
    if (sync_core_speed) {
        ticks = static_cast<u64>(f64(ticks) / speed_limit);
    }
    return ticks;
}

/// Inverse of ScaleTicksToGuest for guest-supplied nanosecond timeouts.
///
/// On hardware, CNTPCT and the kernel's sleeps share one oscillator, so a
/// timeout the guest computes from its own counter lines up with the counter.
/// When the guest counter is scaled (fast_cpu_time, core-speed sync), an
/// unscaled timeout silently lives in a different time base than the counter;
/// converting here keeps svcSleepThread / WaitSynchronization / arbiter /
/// condvar / IPC timeouts in the same base the guest observes.
[[nodiscard]] inline s64 ScaleTimeoutNsFromGuest(s64 timeout_ns, Settings::CpuClock clock,
                                                 bool sync_core_speed, f64 speed_limit) {
    u64 scaled = static_cast<u64>(timeout_ns);
    if (const u32 target = CpuClockTargetMhz(clock); target != CPU_CLOCK_BASE_MHZ) {
        scaled = static_cast<u64>((static_cast<unsigned __int128>(scaled) * CPU_CLOCK_BASE_MHZ) /
                                  target);
    }
    if (sync_core_speed) {
        scaled = static_cast<u64>(f64(scaled) * speed_limit);
    }
    constexpr u64 kMax = static_cast<u64>((std::numeric_limits<s64>::max)());
    return static_cast<s64>(scaled > kMax ? kMax : scaled);
}

} // namespace Core::Timing
