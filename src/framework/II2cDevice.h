#pragma once

#include <cstdint>
#include <cstddef>

#include "framework/MessageBus.h"

// II2cDevice — interface for any device sitting on an I2C bus.
//
// This is NOT an Active Object. Implementations are plain classes that the
// I2cBusManager owns pointers to and calls synchronously during its poll.
//
// The I2cBusManager is the sole Active Object that touches the I2C
// peripheral. It performs the raw byte-level transaction (START, address,
// read N bytes, STOP) and then hands the bytes to the device via
// processData(). The device knows how to interpret those bytes for its
// specific hardware (calibration, transfer functions, etc.) and publishes
// a typed message to the message bus.
//
// This separation means:
//   - The bus manager is generic — it doesn't know pressure from temperature
//   - New device types are added without modifying the bus manager
//   - Each device encapsulates its own domain knowledge
//   - The bus manager still serializes all I2C access (Samek's key insight)

class II2cDevice
{
public:
    virtual ~II2cDevice() = default;

    // 7-bit I2C slave address (e.g. 0x28, 0x36)
    virtual uint8_t address() const = 0;

    // How many bytes to read from this device per transaction.
    // On real hardware this maps directly to the HAL read length.
    virtual size_t readSize() const = 0;

    // Called by the bus manager after a successful I2C read.
    // The device interprets the raw bytes (calibration, transfer function,
    // status checks) and publishes a typed message to the bus.
    virtual void processData(const uint8_t* data, size_t len, IMessageBus& bus) = 0;

    // Called by the bus manager when the I2C transaction fails (NACK,
    // timeout, arbitration lost). The device can publish a fault message
    // or take corrective action.
    virtual void onReadFault(IMessageBus& bus) = 0;

    // --- Simulation support (would not exist on real hardware) ---
    // Fills the buffer with simulated raw bytes as if an I2C read occurred.
    // The bus manager calls this instead of HAL_I2C_Master_Receive().
    virtual void simulateRead(uint8_t* buf, size_t len, uint32_t tick_count) = 0;
};
