#include "Controller.h"
#include "bsp/bsp.h"

void Controller::on_receive(const TemperatureReading& msg)
{
    bsp::printf("[Controller] Temperature reading: %.1f C\n", msg.temperature_C);
}

void Controller::on_receive(const SetPoint& msg)
{
    bsp::printf("[Controller] Set point updated: %.1f C\n", msg.target_C);
}

void Controller::on_receive_unknown(const etl::imessage& msg)
{
    bsp::printf("[Controller] Unknown message id: %d\n", int(msg.get_message_id()));
}
