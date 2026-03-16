#pragma once

#include <cstdint>

#include "framework/I2cTransaction.h"
#include "framework/MessageBus.h"

// II2cDevice — interface for any device sitting on an I2C bus.
//
// This is NOT an Active Object. Implementations are plain classes that the
// I2cBusManager owns pointers to and calls during its event processing.
//
// The bus manager uses an interrupt-driven (DMA) flow:
//   1. On Tick, calls nextTransaction() to ask what the device needs
//   2. If non-NONE, starts a DMA transfer (non-blocking)
//   3. When the ISR fires, calls simulateTransaction() from ISR context
//      (on real HW: reads the DMA result buffer instead)
//   4. Posts I2cTransferComplete to its own queue
//   5. On poll, calls processResult() in thread context
//
// This separation means:
//   - The bus manager is generic — it doesn't know pressure from temperature
//   - New device types are added without modifying the bus manager
//   - Each device encapsulates its own domain knowledge and sequencing state
//   - The bus manager still serializes all I2C access (Samek's key insight)
//
// Transaction types supported (all master-initiated, talking to slave devices):
//   TRANSMIT  — send bytes to the device (e.g. command, config)
//   RECEIVE   — read bytes from the device (e.g. sensor data)
//   MEM_WRITE — write to a specific register address on the device
//   MEM_READ  — set register pointer then read back (most common sensor pattern)

class II2cDevice
{
public:
    virtual ~II2cDevice() = default;

    // 7-bit I2C slave address (e.g. 0x28, 0x36)
    virtual uint8_t address() const = 0;

    // Called every poll cycle. Return the transaction the device needs
    // this cycle, or a transaction with type NONE to skip bus activity.
    // The device may maintain internal state to sequence multi-step operations.
    virtual I2cTransaction nextTransaction() = 0;

    // Called by the bus manager in thread context (from on_receive(I2cTransferComplete))
    // after a DMA transfer completes. result.success indicates whether the bus ACKed.
    // For read transactions, result.rxData contains the received bytes when success == true.
    // The device interprets the data and publishes typed messages to the bus.
    virtual void processResult(const I2cResult& result, IMessageBus& bus) = 0;

    // --- Simulation support (would not exist on real hardware) ---
    // Fills result as if the HAL/DMA executed the given transaction.
    // Called from ISR context (onIsrCallback). On real hardware, the DMA
    // buffer already has the data and this function is not needed.
    virtual void simulateTransaction(const I2cTransaction& txn,
                                     I2cResult& result,
                                     uint32_t tick_count) = 0;
};
