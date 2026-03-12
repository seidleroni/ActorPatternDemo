#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "framework/ActiveObject.h"
#include "framework/MessageBus.h"
#include "messages/messages.h"

class Simulator : public ActiveObject<Simulator, 8, HeaterCommand, Tick>
{
public:
    Simulator(etl::message_router_id_t id, MessageBus<5>& bus, float initial_temp_C);

    void on_receive(const HeaterCommand& msg);
    void on_receive(const Tick& msg);
    void on_receive_unknown(const etl::imessage& msg);

private:
    MessageBus<5>* bus_;
    float temp_C_;
    bool  heater_on_ = false;
};

#endif // SIMULATOR_H
