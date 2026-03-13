#include "TestActor.h"

#include <gtest/gtest.h>

// 1. receive() queues the message but does not process it until poll().
TEST(ActiveObject, ReceiveQueuesButDoesNotProcess)
{
    TestActor actor;
    TemperatureReading msg(25.0f);

    actor.receive(msg);

    EXPECT_TRUE(actor.m_received_ids.empty());

    actor.poll();

    ASSERT_EQ(actor.m_received_ids.size(), 1u);
    EXPECT_EQ(actor.m_received_ids[0], MSG_TEMPERATURE_READING);
    EXPECT_FLOAT_EQ(actor.m_temperatures[0], 25.0f);
}

// 2. A single poll() drains all queued messages — nothing left to process on a second poll.
TEST(ActiveObject, PollDrainsEntireQueue)
{
    TestActor actor;

    actor.receive(TemperatureReading(10.0f));
    actor.receive(SetPoint(20.0f));
    actor.receive(TemperatureReading(30.0f));

    actor.poll();
    
    // expect poll to have drained all 3 messages from queue
    EXPECT_EQ(actor.m_received_ids.size(), 3u);
}

// 3. Messages are dispatched in FIFO order.
TEST(ActiveObject, MessagesProcessedInFifoOrder)
{
    TestActor actor;

    actor.receive(TemperatureReading(10.0f));
    actor.receive(SetPoint(20.0f));
    actor.receive(TemperatureReading(30.0f));

    actor.poll();

    ASSERT_EQ(actor.m_received_ids.size(), 3u);

    // Message 0: TemperatureReading(10.0f)
    EXPECT_EQ(actor.m_received_ids[0], MSG_TEMPERATURE_READING);
    EXPECT_FLOAT_EQ(actor.m_temperatures[0], 10.0f);

    // Message 1: SetPoint(20.0f)
    EXPECT_EQ(actor.m_received_ids[1], MSG_SET_POINT);
    EXPECT_FLOAT_EQ(actor.m_setpoints[0], 20.0f);

    // Message 2: TemperatureReading(30.0f)
    EXPECT_EQ(actor.m_received_ids[2], MSG_TEMPERATURE_READING);
    EXPECT_FLOAT_EQ(actor.m_temperatures[1], 30.0f);
}

// 4. The 5th message into a size-4 queue is dropped; only 4 are processed.
TEST(ActiveObject, QueueFullDropsMessage)
{
    TestActor actor;

    actor.receive(TemperatureReading(1.0f));
    actor.receive(TemperatureReading(2.0f));
    actor.receive(TemperatureReading(3.0f));
    actor.receive(TemperatureReading(4.0f));
    actor.receive(TemperatureReading(5.0f));  // should be dropped

    actor.poll();

    EXPECT_EQ(actor.m_temperatures.size(), 4u);
    EXPECT_FLOAT_EQ(actor.m_temperatures[3], 4.0f);
}

// 5. Each message type routes to its correct on_receive overload.
TEST(ActiveObject, CorrectOverloadCalledPerType)
{
    TestActor actor;

    actor.receive(TemperatureReading(42.0f));
    actor.receive(SetPoint(55.0f));
    actor.poll();

    EXPECT_EQ(actor.m_temperatures.size(), 1u);
    EXPECT_FLOAT_EQ(actor.m_temperatures[0], 42.0f);

    EXPECT_EQ(actor.m_setpoints.size(), 1u);
    EXPECT_FLOAT_EQ(actor.m_setpoints[0], 55.0f);
}

// 6. A message type not in the actor's type list is silently ignored (never queued).
TEST(ActiveObject, UnhandledMessageTypeNotQueued)
{
    TestActor actor;

    HeaterCommand cmd(true);  // TestActor doesn't handle HeaterCommand
    actor.receive(cmd);
    actor.poll();

    EXPECT_TRUE(actor.m_received_ids.empty());
    EXPECT_TRUE(actor.m_temperatures.empty());
    EXPECT_TRUE(actor.m_setpoints.empty());
}

// 7. The two-arg receive(dest_id, msg) delegates to the one-arg receive().
TEST(ActiveObject, AddressedReceiveDelegatesToBroadcast)
{
    TestActor actor;

    TemperatureReading msg(99.0f);
    actor.receive(42, msg);  // addressed delivery
    actor.poll();

    ASSERT_EQ(actor.m_received_ids.size(), 1u);
    EXPECT_EQ(actor.m_received_ids[0], MSG_TEMPERATURE_READING);
    EXPECT_FLOAT_EQ(actor.m_temperatures[0], 99.0f);
}

// 8. poll() on an empty queue is a safe no-op.
TEST(ActiveObject, PollOnEmptyQueueIsNoOp)
{
    TestActor actor;

    actor.poll();  // should not crash or have side effects

    EXPECT_TRUE(actor.m_received_ids.empty());
}

// 9. Multiple receive→poll cycles work correctly.
TEST(ActiveObject, MultiplePollCycles)
{
    TestActor actor;

    // Cycle 1
    actor.receive(TemperatureReading(10.0f));
    actor.poll();
    EXPECT_EQ(actor.m_temperatures.size(), 1u);

    // Cycle 2
    actor.receive(SetPoint(20.0f));
    actor.receive(TemperatureReading(30.0f));
    actor.poll();

    EXPECT_EQ(actor.m_temperatures.size(), 2u);
    EXPECT_EQ(actor.m_setpoints.size(), 1u);
    EXPECT_EQ(actor.m_received_ids.size(), 3u);
}
