#pragma once

#include "framework/ActiveObject.h"
#include "messages/messages.h"

#include <vector>

// Minimal ActiveObject subclass for testing. Records all handler calls
// so tests can inspect what was dispatched, in what order, and with what payload.
// Queue size is intentionally small (4) to make queue-full tests practical.

class TestActor : public ActiveObject<TestActor, 4, TemperatureReading, SetPoint>
{
public:
    explicit TestActor(etl::message_router_id_t id = 1)
        : ActiveObject(id)
    {
    }

    // --- Handler overloads called by CRTP dispatch ---

    void on_receive(const TemperatureReading& msg)
    {
        m_received_ids.push_back(msg.get_message_id());
        m_temperatures.push_back(msg.temperature_C);
    }

    void on_receive(const SetPoint& msg)
    {
        m_received_ids.push_back(msg.get_message_id());
        m_setpoints.push_back(msg.target_C);
    }

    void on_receive_unknown(const etl::imessage& msg)
    {
        m_unknown_ids.push_back(msg.get_message_id());
    }

    // --- Recorded data for test assertions ---

    std::vector<etl::message_id_t> m_received_ids;
    std::vector<float>             m_temperatures;
    std::vector<float>             m_setpoints;
    std::vector<etl::message_id_t> m_unknown_ids;
};
