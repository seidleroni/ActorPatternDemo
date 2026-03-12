#include "Controller.h"
#include "bsp/bsp.h"

Controller::Controller(etl::message_router_id_t id, MessageBus<5>& bus)
    : ActiveObject(id)
{
    fsm_.bus = &bus;
    fsm_.start();
}

void Controller::on_receive(const TemperatureReading& msg)
{
    fsm_.receive(msg);
}

void Controller::on_receive(const SetPoint& msg)
{
    fsm_.receive(msg);
}

void Controller::on_receive(const SensorFault& msg)
{
    fsm_.receive(msg);
}

void Controller::on_receive_unknown(const etl::imessage& msg)
{
    bsp::printf("[Controller] Unknown message id: %d\n", int(msg.get_message_id()));
}
