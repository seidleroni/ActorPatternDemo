#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "framework/ActiveObject.h"
#include "framework/MessageBus.h"
#include "messages/messages.h"

class Simulator : public ActiveObject<Simulator, 8, HeaterCommand, Tick>
{
public:
    Simulator(etl::message_router_id_t id, IMessageBus& bus, float initial_temp_C);

    void on_receive(const HeaterCommand& msg);
    void on_receive(const Tick& msg);
    void on_receive_unknown(const etl::imessage& msg);

private:
    IMessageBus* m_bus;
    float m_temp_C;
    bool  m_heaterOn = false;
};

#endif // SIMULATOR_H
