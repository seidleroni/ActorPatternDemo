#include "PressureSensor.h"
#include "bsp/bsp.h"

#include <cmath>
#include <cstring>

PressureSensor::PressureSensor(uint8_t i2c_address, PressureSensorId sensor_id,
                               float range_min_psi, float range_max_psi,
                               float sim_initial_psi, float sim_drift_rate)
    : m_address(i2c_address)
    , m_sensorId(sensor_id)
    , m_rangeMin_psi(range_min_psi)
    , m_rangeMax_psi(range_max_psi)
    , m_simPressure_psi(sim_initial_psi)
    , m_simDriftRate(sim_drift_rate)
{
}

// --- II2cDevice: nextTransaction ---
// This sensor always wants a plain 4-byte receive — no register address needed.
// The Honeywell HSC begins transmitting data immediately after the START condition.
I2cTransaction PressureSensor::nextTransaction()
{
    I2cTransaction txn{};
    txn.type  = I2cTransaction::RECEIVE;
    txn.rxLen = WIRE_BYTES;
    return txn;
}

// --- II2cDevice: processResult ---
// Called by the bus manager after the I2C transaction completes.
// We parse the raw wire bytes, check status, convert to PSI, and publish.
void PressureSensor::processResult(const I2cResult& result, IMessageBus& bus)
{
    if (!result.success)
    {
        bsp::printf("[Pressure]   NACK from sensor 0x%02X — bus fault!\n", m_address);
        bus.publish(I2cBusFault(m_address));
    }
    else
    {
        ParsedReading parsed = parseWireBytes(result.rxData, result.rxLen);

        if (parsed.status != 0)
        {
            // Status != 0 means stale data (1) or diagnostic fault (2..3)
            bsp::printf("[Pressure]   Sensor 0x%02X reports fault (status=%d)\n",
                        m_address, parsed.status);
            bus.publish(I2cBusFault(m_address));
        }
        else
        {
            float psi = 0.0f;
            bool ok = convertCounts(parsed.pressure_counts, psi);

            if (ok)
            {
                bus.publish(PressureReading(m_sensorId, psi));
            }
            else
            {
                bsp::printf("[Pressure]   Sensor 0x%02X conversion out of range\n", m_address);
                bus.publish(I2cBusFault(m_address));
            }
        }
    }
}

// --- Wire protocol parsing ---
// Honeywell HSC 4-byte format:
//   byte 0: [status(2) | pressure_hi(6)]
//   byte 1: [pressure_lo(8)]
//   byte 2: [temperature_hi(8)]
//   byte 3: [temperature_lo(3) | 0(5)]
PressureSensor::ParsedReading PressureSensor::parseWireBytes(
    const uint8_t* data, size_t len) const
{
    ParsedReading result{};

    if (len >= WIRE_BYTES)
    {
        result.status             = (data[0] >> 6) & 0x03;
        result.pressure_counts    = (static_cast<uint16_t>(data[0] & 0x3F) << 8) | data[1];
        result.temperature_counts = (static_cast<uint16_t>(data[2]) << 3) | (data[3] >> 5);
    }
    else
    {
        result.status = 2;  // treat short read as fault
    }

    return result;
}

// --- Transfer function ---
// Honeywell: P = (counts - 1638) * (Pmax - Pmin) / (14745 - 1638) + Pmin
bool PressureSensor::convertCounts(uint16_t counts, float& out_psi) const
{
    float fraction = static_cast<float>(counts - COUNT_MIN)
                   / static_cast<float>(COUNT_MAX - COUNT_MIN);

    out_psi = fraction * (m_rangeMax_psi - m_rangeMin_psi) + m_rangeMin_psi;

    // Sanity check — counts outside 10%-90% range indicate a fault
    bool ok = (counts >= COUNT_MIN && counts <= COUNT_MAX);

    return ok;
}

// --- Simulation ---
// Fills result as if HAL_I2C_Master_Receive() ran against this sensor.
// The bus manager calls this instead of the real HAL function.
void PressureSensor::simulateTransaction(const I2cTransaction& txn,
                                         I2cResult& result,
                                         uint32_t tick_count)
{
    result = I2cResult{};

    if (txn.type == I2cTransaction::RECEIVE && txn.rxLen >= WIRE_BYTES)
    {
        result.success = true;
        result.rxLen   = WIRE_BYTES;

        // Simulate a sensor fault every 25 ticks on P2
        bool fault = (m_sensorId == PRESSURE_P2 && tick_count > 0 && (tick_count % 25) == 0);

        if (fault)
        {
            // Status = 2 (diagnostic condition) in the top 2 bits
            result.rxData[0] = (2 << 6);
        }
        else
        {
            // Drift the "true" pressure
            m_simPressure_psi += m_simDriftRate;

            // Add noise
            float noise    = 0.05f * std::sin(static_cast<float>(tick_count) * 0.7f + m_address);
            float pressure = m_simPressure_psi + noise;

            // Reverse transfer function: PSI → ADC counts
            float fraction = (pressure - m_rangeMin_psi) / (m_rangeMax_psi - m_rangeMin_psi);
            auto counts = static_cast<uint16_t>(fraction * (COUNT_MAX - COUNT_MIN) + COUNT_MIN);

            // Encode into Honeywell wire format
            // byte 0: [status=0 (2 bits) | pressure_hi (6 bits)]
            // byte 1: [pressure_lo (8 bits)]
            result.rxData[0] = static_cast<uint8_t>((counts >> 8) & 0x3F);
            result.rxData[1] = static_cast<uint8_t>(counts & 0xFF);
            result.rxData[2] = 0x40;  // ~25 C temperature placeholder
            result.rxData[3] = 0x00;
        }
    }
}
