#include "Simulator.h"
#include "bsp/bsp.h"

Simulator::Simulator(etl::message_router_id_t id, MessageBus<5>& bus, float initial_temp_C)
    : ActiveObject(id)
    , bus_(&bus)
    , temp_C_(initial_temp_C)
{
}

void Simulator::on_receive(const HeaterCommand& msg)
{
    heater_on_ = msg.enable;
}

void Simulator::on_receive(const Tick& /*msg*/)
{
    temp_C_ += heater_on_ ? 0.5f : -0.2f;
    bus_->publish(TemperatureReading(temp_C_));
}

void Simulator::on_receive_unknown(const etl::imessage& msg)
{
    bsp::printf("[Simulator] Unknown message id: %d\n", int(msg.get_message_id()));
}
