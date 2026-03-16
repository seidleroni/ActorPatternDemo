#pragma once

#include <cstdint>

#include "etl/function.h"

#include "bsp/bsp_i2c.h"
#include "framework/ActiveObject.h"
#include "framework/MessageBus.h"
#include "framework/II2cDevice.h"
#include "framework/I2cTransaction.h"
#include "messages/messages.h"

// I2cBusManager — Active Object that exclusively owns the I2C bus.
//
// Uses interrupt-driven (DMA) I2C transfers with Samek's canonical ISR pattern:
//
//   Tick arrives →  start DMA for next device (non-blocking, returns immediately)
//   ...hardware completes...
//   ISR fires →  etl::callback_service dispatches to onIsrCallback()
//   onIsrCallback() →  posts I2cTransferComplete to own queue
//   poll() →  on_receive(I2cTransferComplete) → processResult → start next or IDLE
//
// The queue is the thread-safe boundary between ISR context and AO context.
// Following Samek's QP/C++ pattern, the queue protects itself — receive()
// and poll() both enter a critical section (bsp::CriticalSection) around
// queue operations. Callers never need to think about ISR safety.
// On Cortex-M this is a brief __disable_irq()/__enable_irq() pair.
// On PC simulation the critical section is a no-op (single-threaded).
//
// ETL bridge: etl::callback_service + etl::function_mp maps the C-linkage
// ISR (extern "C" void I2C1_EV_IRQHandler) to our C++ member function
// onIsrCallback(). This is compile-time binding with zero overhead.

template <size_t MAX_DEVICES>
class I2cBusManager : public ActiveObject<I2cBusManager<MAX_DEVICES>, 8, Tick, I2cTransferComplete>
{
    using Self = I2cBusManager<MAX_DEVICES>;
    using Base = ActiveObject<Self, 8, Tick, I2cTransferComplete>;
    friend typename Base::Router;

public:
    I2cBusManager(etl::message_router_id_t id, IMessageBus& bus)
        : Base(id)
        , m_bus(&bus)
        , m_isrCallback(*this)
    {
        // Register our ISR callback with the BSP callback_service.
        // When I2C1_EV_IRQHandler fires, the callback_service dispatches to
        // our onIsrCallback() member function via etl::function_mp.
        bsp::getI2cCallbackService().register_callback<bsp::I2C1_EV_IRQ>(m_isrCallback);
    }

    // Register a device on this bus. The caller retains ownership of the
    // device — it must outlive the bus manager.
    // Returns false if the device table is full.
    bool addDevice(II2cDevice& device)
    {
        bool added = false;

        if (m_deviceCount < MAX_DEVICES)
        {
            m_devices[m_deviceCount] = &device;
            ++m_deviceCount;
            added = true;
        }

        return added;
    }

private:
    enum BusState { IDLE, WAITING_FOR_TRANSFER, TRANSFER_COMPLETE };

    // Tick handler — starts the first DMA transfer if bus is idle.
    // Returns immediately after starting the transfer (non-blocking).
    // The result arrives later via I2cTransferComplete from the ISR.
    void on_receive(const Tick& /*msg*/)
    {
        ++m_tickCount;

        if (m_busState == IDLE && m_deviceCount > 0)
        {
            startNextTransfer(0);
        }
        // If WAITING_FOR_TRANSFER, the bus is busy — ignore this tick.
        // The transfer will complete asynchronously via the ISR.
    }

    // Called when a DMA transfer completes (posted by onIsrCallback via ISR).
    // Delivers the result to the device, then starts the next transfer or
    // returns to IDLE.
    void on_receive(const I2cTransferComplete& msg)
    {
        bsp::printf("[I2cBus]     Processing transfer complete for device %d\n",
                    int(msg.deviceIndex));

        if (msg.deviceIndex < m_deviceCount)
        {
            II2cDevice& dev = *m_devices[msg.deviceIndex];
            dev.processResult(msg.result, *m_bus);
        }

        // Try to start the next device's transfer
        startNextTransfer(msg.deviceIndex + 1);
    }

    void on_receive_unknown(const etl::imessage& msg)
    {
        bsp::printf("[I2cBus]     Unknown message id: %d\n", int(msg.get_message_id()));
    }

    // ISR callback — called from interrupt context via etl::callback_service.
    // Does MINIMAL work: reads the DMA result and posts an I2cTransferComplete
    // event to our own queue. No searching, no processing — just post and return.
    //
    // This is Samek's core principle: the ISR posts an event and returns
    // immediately. All real processing happens later in poll() context.
    //
    // The queue's receive() uses a built-in critical section (following Samek's
    // QP/C++ pattern), so this is safe to call from interrupt context.
    void onIsrCallback(size_t /*irq_id*/)
    {
        bsp::printf("[I2cBus]     ISR callback -> posting I2cTransferComplete\n");

        // We already know which device is active — m_currentDevice was set
        // by startNextTransfer() before the DMA was kicked off.
        I2cResult result{};
        const I2cTransaction& txn = bsp::getPendingTransaction();

        // In simulation: the device fills the result.
        // On real hardware: the DMA buffer already has the data, and we'd
        // copy it into result.rxData here:
        //   result.success = (HAL_I2C_GetError(&hi2c1) == HAL_I2C_ERROR_NONE);
        //   memcpy(result.rxData, m_dmaRxBuffer, m_pendingRxLen);
        //   result.rxLen = m_pendingRxLen;
        m_devices[m_currentDevice]->simulateTransaction(txn, result, m_tickCount);

        // Clear the pending transfer (acknowledge the interrupt)
        bsp::clearPendingTransfer();

        // Post the completion event to our own queue.
        // receive() enters a critical section internally, so this is
        // safe even from true interrupt context on real hardware.
        this->receive(I2cTransferComplete(result, static_cast<uint8_t>(m_currentDevice)));

        m_busState = TRANSFER_COMPLETE;
    }

    // Scan from startIndex for a device with a non-NONE transaction.
    // If found, start the DMA transfer and set state to WAITING_FOR_TRANSFER.
    // If none found, set state to IDLE.
    void startNextTransfer(size_t startIndex)
    {
        bool started = false;

        for (size_t i = startIndex; i < m_deviceCount && !started; ++i)
        {
            II2cDevice& dev = *m_devices[i];
            I2cTransaction txn = dev.nextTransaction();

            if (txn.type != I2cTransaction::NONE)
            {
                m_currentDevice = i;
                m_busState = WAITING_FOR_TRANSFER;
                bsp::i2cStartDmaTransfer(txn, dev.address());
                started = true;
            }
        }

        if (!started)
        {
            m_busState = IDLE;
        }
    }

    IMessageBus*  m_bus;
    II2cDevice*   m_devices[MAX_DEVICES]{};
    size_t        m_deviceCount   = 0;
    uint32_t      m_tickCount     = 0;
    BusState      m_busState      = IDLE;
    size_t        m_currentDevice = 0;

    // etl::function_mp — compile-time binding of our onIsrCallback member function.
    // This is what etl::callback_service dispatches to when the ISR fires.
    // Template args: <ObjectType, ParameterType, &MemberFunction>
    etl::function_mp<Self, size_t, &Self::onIsrCallback> m_isrCallback;
};
