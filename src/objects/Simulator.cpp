#include "Simulator.h"
#include "bsp/bsp.h"

Simulator::Simulator(etl::message_router_id_t id, IMessageBus& bus, float initial_temp_C)
    : ActiveObject(id)
    , m_bus(&bus)
    , m_temp_C(initial_temp_C)
{
}

void Simulator::on_receive(const HeaterCommand& msg)
{
    m_heaterOn = msg.enable;
}

void Simulator::on_receive(const Tick& /*msg*/)
{
    m_temp_C += m_heaterOn ? 0.5f : -0.2f;
    m_bus->publish(TemperatureReading(m_temp_C));
}

void Simulator::on_receive_unknown(const etl::imessage& msg)
{
    bsp::printf("[Simulator] Unknown message id: %d\n", int(msg.get_message_id()));
}
