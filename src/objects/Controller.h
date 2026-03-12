#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "framework/ActiveObject.h"
#include "framework/MessageBus.h"
#include "messages/messages.h"
#include "objects/ControllerFsm.h"

class Controller : public ActiveObject<Controller, 8, TemperatureReading, SetPoint, SensorFault>
{
public:
    explicit Controller(etl::message_router_id_t id, MessageBus<5>& bus);

    void on_receive(const TemperatureReading& msg);
    void on_receive(const SetPoint& msg);
    void on_receive(const SensorFault& msg);
    void on_receive_unknown(const etl::imessage& msg);

private:
    ControllerFsm fsm_;
};

#endif // CONTROLLER_H
