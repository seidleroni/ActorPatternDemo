#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "framework/ActiveObject.h"
#include "messages/messages.h"

class Controller : public ActiveObject<Controller, 8, TemperatureReading, SetPoint>
{
public:
    using ActiveObject::ActiveObject;

    void on_receive(const TemperatureReading& msg);
    void on_receive(const SetPoint& msg);
    void on_receive_unknown(const etl::imessage& msg);
};

#endif // CONTROLLER_H
