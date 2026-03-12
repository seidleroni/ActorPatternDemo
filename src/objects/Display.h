#ifndef DISPLAY_H
#define DISPLAY_H

#include "framework/ActiveObject.h"
#include "messages/messages.h"

// Read-only actor — presents data, never sends messages.
class Display : public ActiveObject<Display, 8, TemperatureReading, StatusUpdate>
{
public:
    using ActiveObject::ActiveObject;

    void on_receive(const TemperatureReading& msg);
    void on_receive(const StatusUpdate& msg);
    void on_receive_unknown(const etl::imessage& msg);
};

#endif // DISPLAY_H
