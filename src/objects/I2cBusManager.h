#pragma once

#include <cstdint>

#include "framework/ActiveObject.h"
#include "framework/MessageBus.h"
#include "framework/II2cDevice.h"
#include "messages/messages.h"

// I2cBusManager — Active Object that exclusively owns the I2C bus.
//
// This is a GENERIC bus scheduler. It knows nothing about pressure sensors,
// temperature sensors, or any specific device. It just knows:
//   1. I have a list of II2cDevice pointers
//   2. On each Tick, I read from each device (address + byte count)
//   3. I hand the raw bytes to the device for interpretation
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
        // On real hardware each iteration is a full I2C transaction:
        //   START → address → read N bytes → STOP
        // Because we are the sole owner of the bus, there's zero contention.
        for (size_t i = 0; i < m_deviceCount; ++i)
        {
            II2cDevice& dev = *m_devices[i];

            // Perform the raw I2C read into a local buffer
            uint8_t buf[MAX_READ_SIZE]{};
            size_t len = dev.readSize();
            bool bus_ok = i2cRead(dev, buf, len);

            if (bus_ok)
            {
                // Hand raw bytes to the device — it knows how to interpret
                // them (calibration, transfer function, status checks) and
                // will publish a typed message to the bus.
                dev.processData(buf, len, *m_bus);
            }
            else
            {
                dev.onReadFault(*m_bus);
            }
        }
    }

    void on_receive_unknown(const etl::imessage& msg)
    {
        bsp::printf("[I2cBus]     Unknown message id: %d\n", int(msg.get_message_id()));
    }

private:
    // Max bytes any single device can request per read.
    // Sized for typical I2C sensors (most are 2-8 bytes).
    static constexpr size_t MAX_READ_SIZE = 16;

    // Perform a raw I2C bus transaction.
    // On real hardware: HAL_I2C_Master_Receive(&hi2c1, addr<<1, buf, len, timeout)
    // Returns true if the bus transaction succeeded (ACK received).
    bool i2cRead(II2cDevice& dev, uint8_t* buf, size_t len)
    {
        // --- Simulation: ask the device to fill the buffer ---
        // On real hardware, replace this with:
        //   HAL_StatusTypeDef rc = HAL_I2C_Master_Receive(
        //       &m_hi2c, dev.address() << 1, buf, len, I2C_TIMEOUT_MS);
        //   return (rc == HAL_OK);
        dev.simulateRead(buf, len, m_tickCount);
        return true;
    }

    IMessageBus*  m_bus;
    II2cDevice*   m_devices[MAX_DEVICES]{};
    size_t        m_deviceCount = 0;
    uint32_t      m_tickCount = 0;
};
