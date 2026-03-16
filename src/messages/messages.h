#pragma once

#include "etl/message.h"
#include "etl/message_types.h"

#include "framework/I2cTransaction.h"

// Message IDs — used by etl::message_bus to route to the correct subscribers.
enum MessageId : etl::message_id_t {
    MSG_TEMPERATURE_READING,
    MSG_SET_POINT,
    MSG_HEATER_COMMAND,
    MSG_STATUS_UPDATE,
    MSG_SENSOR_FAULT,
    MSG_PRESSURE_READING,
    MSG_I2C_BUS_FAULT,
    MSG_I2C_TRANSFER_COMPLETE,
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

// Pressure sensor identification — matches I2C device addresses on the bus.
enum PressureSensorId : uint8_t {
    PRESSURE_P1 = 0,
    PRESSURE_P2 = 1
};

struct PressureReading : etl::message<MSG_PRESSURE_READING> {
    PressureSensorId sensor_id;
    float            pressure_psi;

    PressureReading(PressureSensorId id, float psi)
        : sensor_id(id), pressure_psi(psi) {}
};

struct I2cBusFault : etl::message<MSG_I2C_BUS_FAULT> {
    uint8_t device_address;

    explicit I2cBusFault(uint8_t addr) : device_address(addr) {}
};

// I2cTransferComplete — posted by the ISR callback to the I2cBusManager's queue.
// This is the event that crosses the ISR→Active Object boundary.
// On real hardware, the ISR fires when DMA completes an I2C transfer.
struct I2cTransferComplete : etl::message<MSG_I2C_TRANSFER_COMPLETE> {
    I2cResult result;
    uint8_t   deviceIndex;

    I2cTransferComplete(const I2cResult& res, uint8_t idx)
        : result(res), deviceIndex(idx) {}
};

struct Tick : etl::message<MSG_TICK> {};
