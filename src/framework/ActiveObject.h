#pragma once

#include "bsp/bsp.h"

#include "etl/message_packet.h"
#include "etl/message_router.h"
#include "etl/queue.h"

// ActiveObject is the base class for all active objects in this system.
// It combines message handling (via etl::message_router CRTP) with an
// internal queue, so each object processes messages with run-to-completion
// semantics when polled from the main super-loop.
//
// How it works:
//   1. The message bus calls receive() to deliver a message.
//   2. receive() does NOT process the message immediately. Instead, it
//      stores the message in an etl::message_packet and pushes it onto
//      an internal queue. This decouples delivery from processing.
//   3. The main super-loop calls poll() on each actor in turn.
//   4. poll() drains the queue: for each packet, dispatch() extracts
//      the message and hands it to the CRTP base class, which routes
//      it to the derived class's on_receive() overload.
//
// Why message_packet?
//   ETL messages are polymorphic (they inherit from etl::imessage), so we
//   can't store them directly in a fixed-size queue by value — we'd slice
//   them. etl::message_packet is a type-erased container that uses internal
//   aligned storage (no heap) sized to hold the largest message type.
//   It handles copying via placement new and retrieval via get().
//
// Template parameters:
//   TDerived    — the concrete derived class (CRTP pattern)
//   QUEUE_SIZE  — fixed capacity of the internal message queue
//   TMessages   — the set of concrete message types this object handles
//
// Usage:
//   class Controller : public ActiveObject<Controller, 8, TemperatureReading, SetPoint>
//   {
//       void on_receive(const TemperatureReading& msg) { ... }
//       void on_receive(const SetPoint& msg)           { ... }
//       void on_receive_unknown(const etl::imessage&)  { ... }
//   };

template <typename TDerived, size_t QUEUE_SIZE, typename... TMessages>
class ActiveObject : public etl::message_router<TDerived, TMessages...>
{
private:
    // Shorthand for the CRTP base class type, used to call the base
    // constructor and to make qualified (non-virtual) calls into the
    // base class's receive() for message dispatch.
    using Router = etl::message_router<TDerived, TMessages...>;

    // Type-erased container that can hold any handled message type by value.
    // Handles alignment, sizing, copy construction, and destruction internally.
    using Packet = etl::message_packet<TMessages...>;

public:
    explicit ActiveObject(etl::message_router_id_t router_id)
        : Router(router_id)
    {
    }

    ActiveObject(const ActiveObject&)            = delete;
    ActiveObject& operator=(const ActiveObject&) = delete;
    ActiveObject(ActiveObject&&)                 = delete;
    ActiveObject& operator=(ActiveObject&&)      = delete;

    // Called by the message bus to deliver a message. Instead of processing
    // it now, we store it in a message_packet and push it onto the queue.
    // Processing is deferred until poll() is called from the super-loop.
    // Messages not in TMessages are silently ignored.
    void receive(const etl::imessage& msg) override
    {
        if (!Packet::accepts(msg))
        {
            // Message type is not in the handled set — ignore silently.
        }
        else if (m_queue.full())
        {
            bsp::printf("[ActiveObject %d] Queue full, dropped message id: %d\n",
                        int(this->get_message_router_id()),
                        int(msg.get_message_id()));
        }
        else
        {
            m_queue.emplace(msg);
        }
    }

    // Overload required by etl::message_router for addressed delivery.
    // We ignore the destination ID and treat it the same as broadcast.
    void receive(etl::message_router_id_t /*dest_id*/,
                 const etl::imessage& msg) override
    {
        receive(msg);
    }

    // Called from the main super-loop. Drains the queue and dispatches
    // each pending message to the derived class's on_receive() handler.
    void poll()
    {
        while (!m_queue.empty())
        {
            dispatch(m_queue.front());
            m_queue.pop();
        }
    }

private:
    // Extracts the message from the packet and passes it to the CRTP
    // base class for dispatch. The qualified call Router::receive()
    // bypasses our override above and goes directly to etl::message_router,
    // which routes to the derived class's matching on_receive() overload.
    void dispatch(const Packet& packet)
    {
        Router::receive(packet.get());
    }

    etl::queue<Packet, QUEUE_SIZE> m_queue;
};
