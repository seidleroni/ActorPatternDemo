#pragma once

#include <cstdint>

#include "framework/II2cDevice.h"
#include "messages/messages.h"

// PressureSensor — device driver for a single I2C pressure sensor.
//
// Implements II2cDevice so it can be registered with any I2cBusManager.
// The bus manager handles the raw I2C transaction; this class knows how
// to interpret the bytes for a Honeywell HSC-series pressure sensor.
//
// On real hardware (e.g. a Honeywell HSCDANN015PA2A3):
//   - The sensor returns 4 bytes: [status|press_hi] [press_lo] [temp_hi] [temp_lo]
//   - processResult() masks status bits, extracts the 14-bit pressure count,
//     applies the transfer function: P = (count - 1638) * (Pmax-Pmin) / 13107 + Pmin
//   - Calibration coefficients could be loaded from EEPROM during init

class PressureSensor : public II2cDevice
{
public:
    // Wire format: 4 bytes from the Honeywell HSC sensor
    static constexpr size_t WIRE_BYTES = 4;

    PressureSensor(uint8_t i2c_address, PressureSensorId sensor_id,
                   float range_min_psi, float range_max_psi,
                   float sim_initial_psi, float sim_drift_rate);

    // --- II2cDevice interface ---
    uint8_t        address()         const override { return m_address; }
    I2cTransaction nextTransaction()       override;
    void           processResult(const I2cResult& result, IMessageBus& bus) override;
    void           simulateTransaction(const I2cTransaction& txn,
                                       I2cResult& result,
                                       uint32_t tick_count) override;

private:
    // Transfer function constants for Honeywell HSC series
    // P = (counts - COUNT_MIN) * (Pmax - Pmin) / (COUNT_MAX - COUNT_MIN) + Pmin
    static constexpr uint16_t COUNT_MIN = 1638;   // 10% of 2^14
    static constexpr uint16_t COUNT_MAX = 14745;  // 90% of 2^14

    // Parse the 4-byte wire format into status + counts
    struct ParsedReading {
        uint8_t  status;            // top 2 bits of byte 0
        uint16_t pressure_counts;   // 14-bit ADC value
        uint16_t temperature_counts;
    };

    ParsedReading parseWireBytes(const uint8_t* data, size_t len) const;
    bool          convertCounts(uint16_t counts, float& out_psi) const;

    uint8_t          m_address;
    PressureSensorId m_sensorId;
    float            m_rangeMin_psi;
    float            m_rangeMax_psi;

    // Simulation state
    float m_simPressure_psi;
    float m_simDriftRate;
};
