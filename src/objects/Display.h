#pragma once

#include "framework/ActiveObject.h"
#include "messages/messages.h"

// Read-only actor — presents data, never sends messages.
class Display : public ActiveObject<Display, 8, TemperatureReading, StatusUpdate, PressureReading, I2cBusFault>
{
    friend Router;

public:
    using ActiveObject::ActiveObject;

private:
    void on_receive(const TemperatureReading& msg);
    void on_receive(const StatusUpdate& msg);
    void on_receive(const PressureReading& msg);
    void on_receive(const I2cBusFault& msg);
    void on_receive_unknown(const etl::imessage& msg);
};
