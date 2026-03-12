#ifndef MESSAGE_BUS_H
#define MESSAGE_BUS_H

#include "etl/message_bus.h"
#include "etl/message_router.h"

// Non-templated interface so actors can hold an IMessageBus* without
// knowing the subscriber capacity.
class IMessageBus
{
public:
    virtual ~IMessageBus() = default;

    virtual void addSubscriber(etl::imessage_router& router) = 0;
    virtual void publish(const etl::imessage& msg) = 0;
};

// Thin wrapper around etl::message_bus with a publish/subscribe vocabulary.
// etl::message_bus uses receive() for publishing, which reads as the bus
// consuming a message rather than distributing one. This wrapper corrects that.
//
// Template parameters:
//   MAX_SUBSCRIBERS — maximum number of subscribers (fixed at compile time, no heap)

template <size_t MAX_SUBSCRIBERS>
class MessageBus : public IMessageBus
{
public:
    void addSubscriber(etl::imessage_router& router) override
    {
        m_bus.subscribe(router);
    }

    void publish(const etl::imessage& msg) override
    {
        m_bus.receive(msg);
    }

private:
    etl::message_bus<MAX_SUBSCRIBERS> m_bus;
};

#endif // MESSAGE_BUS_H
