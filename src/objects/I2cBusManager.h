#pragma once

#include <cstdint>

#include "framework/ActiveObject.h"
#include "framework/MessageBus.h"
#include "framework/II2cDevice.h"
#include "framework/I2cTransaction.h"
#include "messages/messages.h"

// I2cBusManager — Active Object that exclusively owns the I2C bus.
//
// This is a GENERIC bus scheduler. It knows nothing about pressure sensors,
// temperature sensors, or any specific device. It just knows:
//   1. I have a list of II2cDevice pointers
//   2. On each Tick, ask each device what it needs (nextTransaction)
//   3. Execute any non-NONE transaction on the bus
//   4. Deliver the result back to the device (processResult)
//
// New device types are added by implementing II2cDevice and calling
// addDevice() — the bus manager never changes.
//
// Design rationale (Samek's Active Object pattern applied to shared buses):
//   The I2C bus is a shared physical resource. By making it an Active Object,
//   all transactions are serialized through the event queue. No mutexes.
//   No priority inversion. No bus contention.
//
//   Devices are passive collaborators (NOT Active Objects) injected via
//   addDevice(). They have complex domain logic but no independent behavior.

template <size_t MAX_DEVICES>
class I2cBusManager : public ActiveObject<I2cBusManager<MAX_DEVICES>, 8, Tick>
{
    using Base = ActiveObject<I2cBusManager<MAX_DEVICES>, 8, Tick>;

public:
    I2cBusManager(etl::message_router_id_t id, IMessageBus& bus)
        : Base(id)
        , m_bus(&bus)
    {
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

    void on_receive(const Tick& /*msg*/)
    {
        ++m_tickCount;

        // Poll every registered device, one at a time.
        // Each iteration asks the device what it needs, executes it if non-NONE,
        // then delivers the result. Because we are the sole owner of the bus
        // there is zero contention.
        for (size_t i = 0; i < m_deviceCount; ++i)
        {
            II2cDevice& dev = *m_devices[i];

            I2cTransaction txn = dev.nextTransaction();

            if (txn.type != I2cTransaction::NONE)
            {
                I2cResult result = executeTransaction(dev, txn);
                dev.processResult(result, *m_bus);
            }
        }
    }

    void on_receive_unknown(const etl::imessage& msg)
    {
        bsp::printf("[I2cBus]     Unknown message id: %d\n", int(msg.get_message_id()));
    }

private:
    // Execute a transaction against the bus.
    // On real hardware each branch calls the corresponding HAL function:
    //   TRANSMIT  → HAL_I2C_Master_Transmit(&hi2c, addr<<1, txn.txData, txn.txLen, timeout)
    //   RECEIVE   → HAL_I2C_Master_Receive(&hi2c, addr<<1, result.rxData, txn.rxLen, timeout)
    //   MEM_WRITE → HAL_I2C_Mem_Write(&hi2c, addr<<1, txn.regAddress, I2C_MEMADD_SIZE_8BIT, txn.txData, txn.txLen, timeout)
    //   MEM_READ  → HAL_I2C_Mem_Read(&hi2c, addr<<1, txn.regAddress, I2C_MEMADD_SIZE_8BIT, result.rxData, txn.rxLen, timeout)
    // In simulation mode, the device fills the result via simulateTransaction().
    I2cResult executeTransaction(II2cDevice& dev, const I2cTransaction& txn)
    {
        I2cResult result{};

        // --- Simulation: delegate to the device ---
        // On real hardware, replace this body with the appropriate HAL call
        // for txn.type, then set result.success = (rc == HAL_OK).
        dev.simulateTransaction(txn, result, m_tickCount);

        return result;
    }

    IMessageBus*  m_bus;
    II2cDevice*   m_devices[MAX_DEVICES]{};
    size_t        m_deviceCount = 0;
    uint32_t      m_tickCount   = 0;
};
