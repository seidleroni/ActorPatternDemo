#include "bsp/bsp_i2c.h"
#include "bsp/bsp.h"

// --- File-static pending transfer state (simulates hardware registers) ---
// On real hardware, these would be the DMA descriptor and I2C peripheral registers.
// The ISR reads them to know what transfer just completed.
static bool           s_transferPending  = false;
static I2cTransaction s_pendingTxn       = {};
static uint8_t        s_pendingDevAddr   = 0;

namespace bsp
{

I2cCallbackService& getI2cCallbackService()
{
    static I2cCallbackService service;
    return service;
}

void i2cStartDmaTransfer(const I2cTransaction& txn, uint8_t deviceAddress)
{
    // On real hardware:
    //   HAL_I2C_Master_Receive_DMA(&hi2c1, deviceAddress << 1, rxBuf, rxLen);
    // This configures DMA and returns immediately. When the transfer finishes,
    // the DMA TC interrupt fires, which triggers I2C1_EV_IRQHandler.

    s_pendingTxn     = txn;
    s_pendingDevAddr = deviceAddress;
    s_transferPending = true;

    bsp::printf("[BSP]        I2C DMA started for device 0x%02X\n", deviceAddress);
}

bool i2cTransferPending()
{
    return s_transferPending;
}

const I2cTransaction& getPendingTransaction()
{
    return s_pendingTxn;
}

uint8_t getPendingDeviceAddress()
{
    return s_pendingDevAddr;
}

void clearPendingTransfer()
{
    s_transferPending = false;
}

} // namespace bsp

// --- C-linkage Interrupt Service Routine ---
// On real hardware, this is the actual ISR vector registered in the startup file.
// It does MINIMAL work: just dispatches through etl::callback_service.
// All real processing happens later in the Active Object's poll() context.
//
// This is Miro Samek's key insight: the ISR is NOT the place to do work.
// It just posts an event (via the callback chain) to the Active Object's queue.
extern "C" void I2C1_EV_IRQHandler()
{
    bsp::printf("[ISR]        I2C1_EV_IRQHandler fired\n");

    // Dispatch through etl::callback_service to the registered C++ callback.
    // The callback_service maps the interrupt vector ID to the correct
    // etl::function_mp, which calls the bound member function.
    bsp::getI2cCallbackService().callback<bsp::I2C1_EV_IRQ>();
}

// Defined after the ISR so it can call I2C1_EV_IRQHandler() directly
// without a forward declaration inside a namespace (not allowed by MSVC).
namespace bsp
{

void simulateI2cInterrupt()
{
    // On real hardware this function does not exist. The NVIC fires
    // I2C1_EV_IRQHandler asynchronously when DMA completes.
    // In simulation, we call it explicitly from the main loop.
    if (s_transferPending)
    {
        I2C1_EV_IRQHandler();
    }
}

} // namespace bsp
