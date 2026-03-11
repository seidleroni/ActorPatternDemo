#ifndef MESSAGES_H
#define MESSAGES_H

#include "etl/message.h"
#include "etl/message_types.h"

// Each message ID maps to one message struct below.
// etl::message_bus uses these IDs at runtime to route a message to every
// subscribed router that declared it handles that ID.
enum MessageId : etl::message_id_t {
    MSG_TEMPERATURE_READING,  // Sensor  -> Controller, Display
    MSG_SET_POINT,            // External -> Controller
    MSG_HEATER_COMMAND,       // Controller -> Actuator
    MSG_STATUS_UPDATE         // Controller -> Display
};

// Inheriting etl::message<ID> stamps the message with its ID at compile time,
// so the bus can dispatch it without any virtual calls or RTTI.

struct TemperatureReading : etl::message<MSG_TEMPERATURE_READING> {
    float temperature_C;  // degrees Celsius

    explicit TemperatureReading(float temp) : temperature_C(temp) {}
};

struct SetPoint : etl::message<MSG_SET_POINT> {
    float target_C;  // desired temperature in degrees Celsius

    explicit SetPoint(float target) : target_C(target) {}
};

struct HeaterCommand : etl::message<MSG_HEATER_COMMAND> {
    bool enable;  // true = turn heater on, false = turn heater off

    explicit HeaterCommand(bool en) : enable(en) {}
};

struct StatusUpdate : etl::message<MSG_STATUS_UPDATE> {
    float current_C;  // current temperature
    float target_C;   // set point
    bool  heater_on;  // current heater state

    StatusUpdate(float current, float target, bool heater)
        : current_C(current), target_C(target), heater_on(heater) {}
};

#endif // MESSAGES_H
