#ifndef MESSAGE_BUS_H
#define MESSAGE_BUS_H

#include "etl/message_bus.h"
#include "etl/message_router.h"

// Thin wrapper around etl::message_bus with a publish/subscribe vocabulary.
// etl::message_bus uses receive() for publishing, which reads as the bus
// consuming a message rather than distributing one. This wrapper corrects that.
//
// Template parameters:
//   MAX_SUBSCRIBERS — maximum number of subscribers (fixed at compile time, no heap)

template <size_t MAX_SUBSCRIBERS>
class MessageBus
{
public:
    void addSubscriber(etl::imessage_router& router)
    {
        bus_.subscribe(router);
    }

    void publish(const etl::imessage& msg)
    {
        bus_.receive(msg);
    }

private:
    etl::message_bus<MAX_SUBSCRIBERS> bus_;
};

#endif // MESSAGE_BUS_H
