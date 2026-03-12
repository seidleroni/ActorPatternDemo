#ifndef MESSAGES_H
#define MESSAGES_H

#include "etl/message.h"
#include "etl/message_types.h"

// Message IDs — used by etl::message_bus to route to the correct subscribers.
enum MessageId : etl::message_id_t {
    MSG_TEMPERATURE_READING,
    MSG_SET_POINT,
    MSG_HEATER_COMMAND,
    MSG_STATUS_UPDATE,
    MSG_SENSOR_FAULT,
    MSG_TICK
};

// Each message inherits etl::message<ID>, stamping it with a compile-time ID
// so the bus can dispatch without virtual calls or RTTI.

struct TemperatureReading : etl::message<MSG_TEMPERATURE_READING> {
    float temperature_C;

    explicit TemperatureReading(float temp) : temperature_C(temp) {}
};

struct SetPoint : etl::message<MSG_SET_POINT> {
    float target_C;

    explicit SetPoint(float target) : target_C(target) {}
};

struct HeaterCommand : etl::message<MSG_HEATER_COMMAND> {
    bool enable;

    explicit HeaterCommand(bool en) : enable(en) {}
};

struct StatusUpdate : etl::message<MSG_STATUS_UPDATE> {
    float current_C;
    float target_C;
    bool  heater_on;

    StatusUpdate(float current, float target, bool heater)
        : current_C(current), target_C(target), heater_on(heater) {}
};

struct SensorFault : etl::message<MSG_SENSOR_FAULT> {};

struct Tick : etl::message<MSG_TICK> {};

#endif // MESSAGES_H
