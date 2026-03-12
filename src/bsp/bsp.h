#ifndef BSP_H
#define BSP_H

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

} // namespace bsp

#endif // BSP_H
