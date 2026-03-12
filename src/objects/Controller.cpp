#include "Controller.h"
#include "bsp/bsp.h"

Controller::Controller(etl::message_router_id_t id, IMessageBus& bus)
    : ActiveObject(id)
{
    m_fsm.m_bus = &bus;
    m_fsm.start();
}

void Controller::on_receive(const TemperatureReading& msg)
{
    m_fsm.receive(msg);
}

void Controller::on_receive(const SetPoint& msg)
{
    m_fsm.receive(msg);
}

void Controller::on_receive(const SensorFault& msg)
{
    m_fsm.receive(msg);
}

void Controller::on_receive_unknown(const etl::imessage& msg)
{
    bsp::printf("[Controller] Unknown message id: %d\n", int(msg.get_message_id()));
}
