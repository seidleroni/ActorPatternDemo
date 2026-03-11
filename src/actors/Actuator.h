#ifndef ACTUATOR_H
#define ACTUATOR_H

#include <iostream>

#include "etl/message_router.h"
#include "messages/messages.h"

// Actuator subscribes only to HeaterCommand.
// In a real system this would drive a GPIO pin; here it just prints.
class Actuator : public etl::message_router<Actuator, HeaterCommand>
{
public:
    using message_router::message_router;

    // Called by the bus when the Controller publishes a HeaterCommand.
    void on_receive(const HeaterCommand& msg)
    {
        std::cout << "[Actuator]   Heater " << (msg.enable ? "ON" : "OFF") << "\n";
    }

    void on_receive_unknown(const etl::imessage& msg)
    {
        std::cout << "[Actuator]   Unknown message id: " << int(msg.get_message_id()) << "\n";
    }
};

#endif // ACTUATOR_H
