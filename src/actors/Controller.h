#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <iomanip>
#include <iostream>

#include "etl/message_router.h"
#include "messages/messages.h"

// Controller subscribes to TemperatureReading and SetPoint.
// Uses CRTP via etl::message_router so the base can call on_receive()
// on the derived type without virtual dispatch.
class Controller : public etl::message_router<Controller, TemperatureReading, SetPoint>
{
public:
    using message_router::message_router;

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
