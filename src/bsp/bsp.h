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
// Following Samek's QP/C++ pattern (QF_INT_DISABLE / QF_INT_ENABLE), these
// are baked into every queue operation so the queue protects itself — callers
// never need to think about ISR safety.
//
// On real hardware the implementation must:
//   1. Actually disable/enable interrupts (__disable_irq / __enable_irq,
//      or BASEPRI manipulation for priority-based masking)
//   2. Act as a compiler memory barrier so the optimizer cannot reorder
//      protected memory operations across the boundary
// Both properties are provided by the hardware intrinsics on Cortex-M.
//
// On PC simulation these are no-ops (single-threaded, no real interrupts).

inline void disableInterrupts() { /* no-op on PC */ }
inline void enableInterrupts()  { /* no-op on PC */ }

// RAII critical section guard. Disables interrupts on construction,
// re-enables on destruction. Guarantees interrupts are always restored,
// even if the protected scope exits early.
class CriticalSection
{
public:
    CriticalSection()  { disableInterrupts(); }
    ~CriticalSection() { enableInterrupts(); }

    CriticalSection(const CriticalSection&)            = delete;
    CriticalSection& operator=(const CriticalSection&) = delete;
};

} // namespace bsp
