#pragma once

// BSP I2C Interrupt Simulation Layer
//
// On real hardware (e.g. STM32), I2C transfers use DMA with interrupt-on-completion.
// The ISR is a plain C function (extern "C"), not a C++ member function.
// ETL's etl::callback_service bridges C-linkage ISRs to C++ member functions.
//
// This BSP layer simulates:
//   1. Starting a DMA transfer (non-blocking)
//   2. ISR firing when the transfer "completes"
//   3. etl::callback_service dispatching to the registered C++ callback
//
// On real hardware, i2cStartDmaTransfer() would configure DMA registers and
// enable the I2C peripheral interrupt. simulateI2cInterrupt() would not exist —
// the NVIC fires the ISR asynchronously when DMA completes.

#include <cstdint>

#include "etl/callback_service.h"
#include "etl/function.h"
#include "framework/I2cTransaction.h"

namespace bsp
{

// Interrupt vector IDs — on real hardware these map to NVIC IRQ numbers.
// The callback_service uses these as indices into its lookup table.
enum I2cIrq : size_t
{
    I2C1_EV_IRQ = 0,
    I2C_IRQ_COUNT
};

// The callback_service that maps interrupt vector IDs to C++ member functions.
// RANGE = number of interrupt vectors we handle.
// OFFSET = 0 (our IRQ IDs start at 0).
using I2cCallbackService = etl::callback_service<I2C_IRQ_COUNT, 0>;

// Returns the singleton callback_service instance.
// On real hardware, this would be initialized once at startup.
I2cCallbackService& getI2cCallbackService();

// Start a non-blocking DMA transfer on the I2C bus.
// On real hardware: configures DMA source/dest, enables I2C interrupt, returns immediately.
// In simulation: stores the pending transfer state for later ISR dispatch.
void i2cStartDmaTransfer(const I2cTransaction& txn, uint8_t deviceAddress);

// Returns true if a simulated transfer is in-flight (waiting for ISR).
bool i2cTransferPending();

// Accessors for "hardware registers" — the ISR reads these to know what completed.
const I2cTransaction& getPendingTransaction();
uint8_t               getPendingDeviceAddress();

// Clear the pending transfer (called after ISR processes it).
void clearPendingTransfer();

// Simulate the hardware interrupt firing.
// On real hardware this function would NOT exist — the NVIC fires asynchronously.
// In our single-threaded simulation, the main loop calls this explicitly.
void simulateI2cInterrupt();

} // namespace bsp
