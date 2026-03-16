#include "bsp/bsp_i2c.h"
#include "framework/MessageBus.h"
#include "objects/I2cBusManager.h"

#include <gtest/gtest.h>

#include <vector>

// --- Stub II2cDevice for testing ---
// Records calls and returns configurable transactions/results.

class StubI2cDevice : public II2cDevice
{
public:
    explicit StubI2cDevice(uint8_t addr) : m_address(addr) {}

    uint8_t address() const override { return m_address; }

    I2cTransaction nextTransaction() override
    {
        ++m_nextTransactionCalls;
        return m_nextTxn;
    }

    void processResult(const I2cResult& result, IMessageBus& /*bus*/) override
    {
        m_processedResults.push_back(result);
    }

    void simulateTransaction(const I2cTransaction& /*txn*/,
                             I2cResult& result,
                             uint32_t /*tick_count*/) override
    {
        result = m_simResult;
    }

    // --- Test configuration ---
    I2cTransaction m_nextTxn{};                       // what nextTransaction() returns
    I2cResult      m_simResult{};                     // what simulateTransaction() fills
    int            m_nextTransactionCalls = 0;
    std::vector<I2cResult> m_processedResults;

private:
    uint8_t m_address;
};

// --- Test fixture ---
// Sets up bus manager with message bus and clears BSP state between tests.

class I2cBusManagerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        // Clear any leftover pending transfer from a prior test
        if (bsp::i2cTransferPending())
        {
            bsp::clearPendingTransfer();
        }
    }

    void TearDown() override
    {
        if (bsp::i2cTransferPending())
        {
            bsp::clearPendingTransfer();
        }
    }

    MessageBus<4> m_bus;
};

// Helper: configure a stub device with a RECEIVE transaction and successful result.
static void configureReceive(StubI2cDevice& dev, uint8_t rxByte)
{
    dev.m_nextTxn.type  = I2cTransaction::RECEIVE;
    dev.m_nextTxn.rxLen = 1;

    dev.m_simResult.success   = true;
    dev.m_simResult.rxData[0] = rxByte;
    dev.m_simResult.rxLen     = 1;
}

// 15. Tick when IDLE starts a DMA transfer for the first device.
TEST_F(I2cBusManagerTest, TickStartsDmaForFirstDevice)
{
    StubI2cDevice dev(0x28);
    configureReceive(dev, 0xAA);

    I2cBusManager<4> mgr(10, m_bus);
    mgr.addDevice(dev);

    mgr.receive(Tick{});
    mgr.poll();

    EXPECT_TRUE(bsp::i2cTransferPending());
    EXPECT_EQ(bsp::getPendingDeviceAddress(), 0x28);
}

// 16. Tick while bus is WAITING_FOR_TRANSFER does not start another transfer.
TEST_F(I2cBusManagerTest, TickWhileBusyIsIgnored)
{
    StubI2cDevice dev(0x28);
    configureReceive(dev, 0xAA);

    I2cBusManager<4> mgr(10, m_bus);
    mgr.addDevice(dev);

    // First tick starts DMA
    mgr.receive(Tick{});
    mgr.poll();
    ASSERT_TRUE(bsp::i2cTransferPending());

    // Record the pending address, then send another tick
    mgr.receive(Tick{});
    mgr.poll();

    // Bus should still show the original pending transfer, not a new one
    EXPECT_TRUE(bsp::i2cTransferPending());
    EXPECT_EQ(bsp::getPendingDeviceAddress(), 0x28);
}

// 17. I2cTransferComplete delivers result to the correct device.
TEST_F(I2cBusManagerTest, TransferCompleteDeliversResult)
{
    StubI2cDevice dev(0x28);
    configureReceive(dev, 0xBB);

    I2cBusManager<4> mgr(10, m_bus);
    mgr.addDevice(dev);

    // Start the transfer
    mgr.receive(Tick{});
    mgr.poll();

    // Simulate ISR completing the transfer
    bsp::simulateI2cInterrupt();
    mgr.poll();

    ASSERT_EQ(dev.m_processedResults.size(), 1u);
    EXPECT_TRUE(dev.m_processedResults[0].success);
    EXPECT_EQ(dev.m_processedResults[0].rxData[0], 0xBB);
}

// 18. Multiple devices are serviced in sequence within one tick cycle.
TEST_F(I2cBusManagerTest, MultipleDevicesServicedInSequence)
{
    StubI2cDevice dev1(0x28);
    StubI2cDevice dev2(0x36);
    configureReceive(dev1, 0x11);
    configureReceive(dev2, 0x22);

    I2cBusManager<4> mgr(10, m_bus);
    mgr.addDevice(dev1);
    mgr.addDevice(dev2);

    // Tick starts DMA for dev1
    mgr.receive(Tick{});
    mgr.poll();
    EXPECT_EQ(bsp::getPendingDeviceAddress(), 0x28);

    // ISR completes dev1 → on_receive(I2cTransferComplete) starts dev2
    bsp::simulateI2cInterrupt();
    mgr.poll();
    ASSERT_EQ(dev1.m_processedResults.size(), 1u);
    EXPECT_TRUE(bsp::i2cTransferPending());
    EXPECT_EQ(bsp::getPendingDeviceAddress(), 0x36);

    // ISR completes dev2 → bus goes IDLE
    bsp::simulateI2cInterrupt();
    mgr.poll();
    ASSERT_EQ(dev2.m_processedResults.size(), 1u);
    EXPECT_FALSE(bsp::i2cTransferPending());
}

// 19. Devices with NONE transactions are skipped.
TEST_F(I2cBusManagerTest, NoneTransactionDevicesAreSkipped)
{
    StubI2cDevice devNone(0x10);
    StubI2cDevice devActive(0x28);

    // devNone returns NONE (default), devActive has a real transaction
    configureReceive(devActive, 0xCC);

    I2cBusManager<4> mgr(10, m_bus);
    mgr.addDevice(devNone);
    mgr.addDevice(devActive);

    mgr.receive(Tick{});
    mgr.poll();

    // Should have skipped devNone and started DMA for devActive
    EXPECT_TRUE(bsp::i2cTransferPending());
    EXPECT_EQ(bsp::getPendingDeviceAddress(), 0x28);
    EXPECT_EQ(devNone.m_processedResults.size(), 0u);
}

// 20. No devices registered — Tick does nothing, no crash.
TEST_F(I2cBusManagerTest, TickWithNoDevicesIsNoOp)
{
    I2cBusManager<4> mgr(10, m_bus);

    mgr.receive(Tick{});
    mgr.poll();

    EXPECT_FALSE(bsp::i2cTransferPending());
}

// 21. Full ISR→AO pipeline: simulateI2cInterrupt dispatches through
//     callback_service → onIsrCallback → posts I2cTransferComplete → poll processes.
TEST_F(I2cBusManagerTest, FullIsrToActiveObjectPipeline)
{
    StubI2cDevice dev1(0x28);
    StubI2cDevice dev2(0x36);
    configureReceive(dev1, 0xAA);
    configureReceive(dev2, 0xBB);

    I2cBusManager<4> mgr(10, m_bus);
    mgr.addDevice(dev1);
    mgr.addDevice(dev2);

    // Simulate the main loop pattern: tick → poll → ISR loop
    mgr.receive(Tick{});
    mgr.poll();

    while (bsp::i2cTransferPending())
    {
        bsp::simulateI2cInterrupt();
        mgr.poll();
    }

    // Both devices should have received their results
    ASSERT_EQ(dev1.m_processedResults.size(), 1u);
    EXPECT_TRUE(dev1.m_processedResults[0].success);
    EXPECT_EQ(dev1.m_processedResults[0].rxData[0], 0xAA);

    ASSERT_EQ(dev2.m_processedResults.size(), 1u);
    EXPECT_TRUE(dev2.m_processedResults[0].success);
    EXPECT_EQ(dev2.m_processedResults[0].rxData[0], 0xBB);
}

// 22. After completing all devices, the bus returns to IDLE and a new Tick
//     starts the cycle again.
TEST_F(I2cBusManagerTest, BusReturnsToIdleAfterAllDevices)
{
    StubI2cDevice dev(0x28);
    configureReceive(dev, 0xDD);

    I2cBusManager<4> mgr(10, m_bus);
    mgr.addDevice(dev);

    // First cycle
    mgr.receive(Tick{});
    mgr.poll();
    bsp::simulateI2cInterrupt();
    mgr.poll();
    ASSERT_EQ(dev.m_processedResults.size(), 1u);
    EXPECT_FALSE(bsp::i2cTransferPending());

    // Second cycle — bus should accept a new Tick
    mgr.receive(Tick{});
    mgr.poll();
    EXPECT_TRUE(bsp::i2cTransferPending());
    EXPECT_EQ(bsp::getPendingDeviceAddress(), 0x28);
}

// 23. addDevice returns false when the device table is full.
TEST_F(I2cBusManagerTest, AddDeviceBeyondCapacityReturnsFalse)
{
    StubI2cDevice d1(0x10), d2(0x20), d3(0x30);

    I2cBusManager<2> mgr(10, m_bus);

    EXPECT_TRUE(mgr.addDevice(d1));
    EXPECT_TRUE(mgr.addDevice(d2));
    EXPECT_FALSE(mgr.addDevice(d3));
}
