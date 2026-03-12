#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <iomanip>
#include <iostream>

#include "framework/ActiveObject.h"
#include "messages/messages.h"

class Controller : public ActiveObject<Controller, 8, TemperatureReading, SetPoint>
{
public:
    using ActiveObject::ActiveObject;

    void on_receive(const TemperatureReading& msg)
    {
        std::cout << "[Controller] Temperature reading: "
                  << std::fixed << std::setprecision(1) << msg.temperature_C << " C\n";
    }

    void on_receive(const SetPoint& msg)
    {
        std::cout << "[Controller] Set point updated: "
                  << std::fixed << std::setprecision(1) << msg.target_C << " C\n";
    }

    void on_receive_unknown(const etl::imessage& msg)
    {
        std::cout << "[Controller] Unknown message id: " << int(msg.get_message_id()) << "\n";
    }
};

#endif // CONTROLLER_H
