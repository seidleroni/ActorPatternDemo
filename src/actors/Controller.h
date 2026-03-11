#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <iomanip>
#include <iostream>

#include "etl/message_router.h"
#include "messages/messages.h"

// Controller subscribes to TemperatureReading and SetPoint.
// etl::message_router<Derived, Msg1, Msg2, ...> uses CRTP (Curiously Recurring
// Template Pattern) so the base class can call on_receive() on the derived type
// without virtual dispatch — a common embedded pattern.
class Controller : public etl::message_router<Controller, TemperatureReading, SetPoint>
{
public:
    // Inherit the base constructor, which takes a router ID.
    // The ID is used by the bus to identify this subscriber.
    using message_router::message_router;

    // Called by the bus when a TemperatureReading is published.
    void on_receive(const TemperatureReading& msg)
    {
        std::cout << "[Controller] Temperature reading: "
                  << std::fixed << std::setprecision(1) << msg.temperature_C << " C\n";
    }

    // Called by the bus when a SetPoint is published.
    void on_receive(const SetPoint& msg)
    {
        std::cout << "[Controller] Set point updated: "
                  << std::fixed << std::setprecision(1) << msg.target_C << " C\n";
    }

    // Required fallback — called for any message ID this router didn't declare.
    void on_receive_unknown(const etl::imessage& msg)
    {
        std::cout << "[Controller] Unknown message id: " << int(msg.get_message_id()) << "\n";
    }
};

#endif // CONTROLLER_H
