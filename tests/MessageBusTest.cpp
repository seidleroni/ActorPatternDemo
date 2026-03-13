#include "TestActor.h"
#include "framework/MessageBus.h"

#include <gtest/gtest.h>

// 10. Bus delivers a published message to a subscribed actor after poll.
TEST(MessageBus, PublishesToSubscriber)
{
    MessageBus<4> bus;
    TestActor actor;

    bus.addSubscriber(actor);
    bus.publish(TemperatureReading(25.0f));
    actor.poll();

    ASSERT_EQ(actor.m_temperatures.size(), 1u);
    EXPECT_FLOAT_EQ(actor.m_temperatures[0], 25.0f);
}

// 11. The same message reaches multiple subscribers.
TEST(MessageBus, PublishesToMultipleSubscribers)
{
    MessageBus<4> bus;
    TestActor actor1(1);
    TestActor actor2(2);

    bus.addSubscriber(actor1);
    bus.addSubscriber(actor2);
    bus.publish(SetPoint(37.5f));

    actor1.poll();
    actor2.poll();

    ASSERT_EQ(actor1.m_setpoints.size(), 1u);
    EXPECT_FLOAT_EQ(actor1.m_setpoints[0], 37.5f);

    ASSERT_EQ(actor2.m_setpoints.size(), 1u);
    EXPECT_FLOAT_EQ(actor2.m_setpoints[0], 37.5f);
}

// 12. Bus delivery only queues; processing is deferred until poll().
TEST(MessageBus, ActorProcessesAfterPoll)
{
    MessageBus<4> bus;
    TestActor actor;

    bus.addSubscriber(actor);
    bus.publish(TemperatureReading(50.0f));

    EXPECT_TRUE(actor.m_received_ids.empty()) << "Should not process before poll";

    actor.poll();

    EXPECT_EQ(actor.m_received_ids.size(), 1u);
}

// 13. Publishing a message type the actor doesn't handle causes no crash.
TEST(MessageBus, UnhandledTypeFromBusIgnored)
{
    MessageBus<4> bus;
    TestActor actor;

    bus.addSubscriber(actor);
    bus.publish(HeaterCommand(true));  // TestActor doesn't handle this
    actor.poll();

    EXPECT_TRUE(actor.m_received_ids.empty());
}

// 14. IMessageBus* virtual dispatch works correctly.
TEST(MessageBus, WorksThroughInterface)
{
    MessageBus<4> bus;
    IMessageBus* ibus = &bus;
    TestActor actor;

    ibus->addSubscriber(actor);
    ibus->publish(TemperatureReading(100.0f));
    actor.poll();

    ASSERT_EQ(actor.m_temperatures.size(), 1u);
    EXPECT_FLOAT_EQ(actor.m_temperatures[0], 100.0f);
}
