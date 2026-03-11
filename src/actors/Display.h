#ifndef DISPLAY_H
#define DISPLAY_H

#include <iomanip>
#include <iostream>

#include "etl/message_router.h"
#include "messages/messages.h"

// Display subscribes to TemperatureReading and StatusUpdate.
// It is responsible solely for presenting data — it never sends messages.
class Display : public etl::message_router<Display, TemperatureReading, StatusUpdate>
{
public:
    using message_router::message_router;

    void on_receive(const TemperatureReading& msg)
    {
        std::cout << "[Display]    Temperature: "
                  << std::fixed << std::setprecision(1) << msg.temperature_C << " C\n";
    }

    // StatusUpdate gives a full snapshot: current temp, target, and heater state.
    void on_receive(const StatusUpdate& msg)
    {
        std::cout << "[Display]    Status — current: "
                  << std::fixed << std::setprecision(1) << msg.current_C
                  << " C  target: " << msg.target_C
                  << " C  heater: " << (msg.heater_on ? "ON" : "OFF") << "\n";
    }

    void on_receive_unknown(const etl::imessage& msg)
    {
        std::cout << "[Display]    Unknown message id: " << int(msg.get_message_id()) << "\n";
    }
};

#endif // DISPLAY_H
