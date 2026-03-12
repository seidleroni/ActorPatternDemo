#include "Actuator.h"
#include "bsp/bsp.h"

void Actuator::on_receive(const HeaterCommand& msg)
{
    bsp::printf("[Actuator]   Heater %s\n", msg.enable ? "ON" : "OFF");
}

void Actuator::on_receive_unknown(const etl::imessage& msg)
{
    bsp::printf("[Actuator]   Unknown message id: %d\n", int(msg.get_message_id()));
}
