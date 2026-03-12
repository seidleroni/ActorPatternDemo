#ifndef ACTIVE_OBJECT_H
#define ACTIVE_OBJECT_H

#include <cstdint>
#include <cstring>

#include "bsp/bsp.h"

#include "etl/message_router.h"
#include "etl/queue.h"

// ActiveObject is the base class for all active objects in this system.
// It combines message handling (via etl::message_router CRTP) with an
// internal queue, so each object processes messages with run-to-completion
// semantics when polled from the main super-loop.
//
// Template parameters:
//   TDerived    — the concrete derived class (CRTP)
//   QUEUE_SIZE  — fixed capacity of the internal message queue
//   TMessages   — concrete message types this object handles
//
// Usage:
//   class Controller : public ActiveObject<Controller, 8, TemperatureReading, SetPoint>
//   {
//       void on_receive(const TemperatureReading& msg) { ... }
//       void on_receive(const SetPoint& msg)           { ... }
//       void on_receive_unknown(const etl::imessage&)  { ... }
//   };
//
// Messages are stored as raw bytes in a fixed-size envelope (no heap, no variant).
// On dequeue, the buffer is reinterpreted as etl::imessage and passed to the
// CRTP base, which dispatches to the correct on_receive() overload.

template <typename TDerived, size_t QUEUE_SIZE, typename... TMessages>
class ActiveObject : public etl::message_router<TDerived, TMessages...>
{
private:
    using Router = etl::message_router<TDerived, TMessages...>;

    static constexpr size_t MAX_MSG_SIZE  = std::max({sizeof(TMessages)...});
    static constexpr size_t MAX_MSG_ALIGN = std::max({alignof(TMessages)...});

    // Static lookup table: message ID -> concrete size in bytes.
    // Built at compile time via pack expansion; used at runtime to know
    // how many bytes to memcpy for each message type.
    struct MsgInfo
    {
        etl::message_id_t id;
        size_t            size;
    };

    static constexpr MsgInfo MSG_TABLE[]      = { {TMessages::ID, sizeof(TMessages)}... };
    static constexpr size_t  MSG_TABLE_SIZE   = sizeof...(TMessages);

    // Fixed-size envelope: holds any handled message as a raw byte copy.
    struct Envelope
    {
        alignas(MAX_MSG_ALIGN) uint8_t data[MAX_MSG_SIZE];
        size_t size;
    };

public:
    explicit ActiveObject(etl::message_router_id_t router_id)
        : Router(router_id)
    {
    }

    ActiveObject(const ActiveObject&)            = delete;
    ActiveObject& operator=(const ActiveObject&) = delete;
    ActiveObject(ActiveObject&&)                 = delete;
    ActiveObject& operator=(ActiveObject&&)      = delete;

    // Intercepts the bus delivery: copies the message into the queue and
    // returns immediately. Processing happens later when poll() is called,
    // preserving run-to-completion semantics.
    void receive(const etl::imessage& msg) override
    {
        const etl::message_id_t id = msg.get_message_id();
        bool handled = false;

        for (size_t i = 0; i < MSG_TABLE_SIZE && !handled; ++i)
        {
            if (MSG_TABLE[i].id == id)
            {
                Envelope env;
                env.size = MSG_TABLE[i].size;
                std::memcpy(env.data, &msg, env.size);

                if (m_queue.full())
                {
                    bsp::printf("[ActiveObject %d] Queue full, dropped message id: %d\n",
                                int(this->get_message_router_id()), int(id));
                }
                else
                {
                    m_queue.push(env);
                }
                handled = true;
            }
        }

        if (!handled)
        {
            bsp::printf("[ActiveObject %d] Unhandled message id: %d\n",
                        int(this->get_message_router_id()), int(id));
        }
    }

    void receive(etl::message_router_id_t /*dest_id*/,
                 const etl::imessage& msg) override
    {
        receive(msg);
    }

    // Drains the queue and dispatches all pending messages.
    // Called from the main super-loop.
    void poll()
    {
        while (!m_queue.empty())
        {
            dispatch(m_queue.front());
            m_queue.pop();
        }
    }

private:
    void dispatch(const Envelope& env)
    {
        // Reinterpret the byte buffer as imessage and pass to the CRTP router.
        // Router::receive() is a non-virtual qualified call — it bypasses our
        // override above and dispatches directly to on_receive() on TDerived.
        const auto& msg = reinterpret_cast<const etl::imessage&>(env.data);
        Router::receive(msg);
    }

    etl::queue<Envelope, QUEUE_SIZE> m_queue;
};

#endif // ACTIVE_OBJECT_H
