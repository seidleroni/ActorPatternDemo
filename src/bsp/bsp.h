#pragma once

// Board Support Package (BSP) — PC simulation layer.
// On real hardware, retarget bsp::printf to UART and bsp::sleep_ms to HAL_Delay.

#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <thread>

namespace bsp
{

inline void printf(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    std::vprintf(fmt, args);
    va_end(args);
}

inline void sleep_ms(uint32_t ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// --- Critical Section (interrupt guard) ---
//
// On real hardware (e.g. ARM Cortex-M):
//   disableInterrupts() → __disable_irq()  (or raise BASEPRI for priority masking)
//   enableInterrupts()  → __enable_irq()   (or restore BASEPRI)
//
// In QP/C++, Samek calls these QF_INT_DISABLE / QF_INT_ENABLE and bakes them
// into every queue operation. The queue protects itself — callers never need
// to think about it. We follow the same principle here.
//
// On PC simulation these are no-ops (single-threaded, no real interrupts).

inline void disableInterrupts() { /* no-op on PC */ }
inline void enableInterrupts()  { /* no-op on PC */ }

// RAII critical section guard. Disables interrupts on construction,
// re-enables on destruction. Use this instead of raw disable/enable
// to guarantee interrupts are always restored, even on early exit.
//
// On Cortex-M this compiles to a single CPSID I / CPSIE I pair.
class CriticalSection
{
public:
    CriticalSection()  { disableInterrupts(); }
    ~CriticalSection() { enableInterrupts(); }

    CriticalSection(const CriticalSection&)            = delete;
    CriticalSection& operator=(const CriticalSection&) = delete;
};

} // namespace bsp
