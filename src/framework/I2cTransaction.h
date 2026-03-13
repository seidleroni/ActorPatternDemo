#pragma once

#include <cstdint>
#include <cstddef>

// I2cTransaction — describes a single I2C master operation requested by a device.
//
// Returned by II2cDevice::nextTransaction() each poll cycle. The bus manager
// executes the transaction and returns an I2cResult.
//
// Transaction types map 1:1 to STM32 HAL calls (or equivalent):
//   TRANSMIT  → HAL_I2C_Master_Transmit()
//   RECEIVE   → HAL_I2C_Master_Receive()
//   MEM_WRITE → HAL_I2C_Mem_Write()
//   MEM_READ  → HAL_I2C_Mem_Read()
//   NONE      → no bus activity this cycle

struct I2cTransaction
{
    enum Type { NONE, TRANSMIT, RECEIVE, MEM_WRITE, MEM_READ };

    static constexpr size_t MAX_TX_SIZE = 16;
    static constexpr size_t MAX_RX_SIZE = 16;

    Type    type       = NONE;
    uint8_t regAddress = 0;              // register/memory address (MEM_READ, MEM_WRITE)
    uint8_t txData[MAX_TX_SIZE]{};       // outbound payload (TRANSMIT, MEM_WRITE)
    size_t  txLen      = 0;             // bytes to send
    size_t  rxLen      = 0;             // bytes to read back (RECEIVE, MEM_READ)
};

// I2cResult — the outcome of an executed I2cTransaction.
//
// Passed back to II2cDevice::processResult() by the bus manager.
// rxData is valid only when success == true and the transaction type reads data.

struct I2cResult
{
    static constexpr size_t MAX_RX_SIZE = I2cTransaction::MAX_RX_SIZE;

    bool    success = false;
    uint8_t rxData[MAX_RX_SIZE]{};      // filled for RECEIVE and MEM_READ
    size_t  rxLen   = 0;               // actual bytes received
};
