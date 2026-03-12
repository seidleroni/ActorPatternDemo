#ifndef ACTUATOR_H
#define ACTUATOR_H

#include <iostream>

#include "framework/ActiveObject.h"
#include "messages/messages.h"

class Actuator : public ActiveObject<Actuator, 8, HeaterCommand>
{
public:
    using ActiveObject::ActiveObject;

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
