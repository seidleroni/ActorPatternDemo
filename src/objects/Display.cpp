#include "Display.h"
#include "bsp/bsp.h"

void Display::on_receive(const TemperatureReading& msg)
{
    bsp::printf("[Display]    Temperature: %.1f C\n", msg.temperature_C);
}

void Display::on_receive(const StatusUpdate& msg)
{
    bsp::printf("[Display]    Status - current: %.1f C  target: %.1f C  heater: %s\n",
                msg.current_C, msg.target_C, msg.heater_on ? "ON" : "OFF");
}

void Display::on_receive_unknown(const etl::imessage& msg)
{
    bsp::printf("[Display]    Unknown message id: %d\n", int(msg.get_message_id()));
}
