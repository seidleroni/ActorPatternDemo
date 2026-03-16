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
//   1. The message bus (or an ISR callback) calls receive() to deliver a message.
//   2. receive() does NOT process the message immediately. Instead, it
//      stores the message in an etl::message_packet and pushes it onto
//      an internal queue. This decouples delivery from processing.
//   3. The main super-loop calls poll() on each actor in turn.
//   4. poll() drains the queue: for each packet, dispatch() extracts
//      the message and hands it to the CRTP base class, which routes
//      it to the derived class's on_receive() overload.
//
// Interrupt safety (Samek's QP/C++ pattern):
//   The queue protects itself. Both receive() and poll() wrap their queue
//   operations in bsp::CriticalSection (interrupt disable/enable). Callers
//   never need to think about whether they're in ISR or thread context —
//   the same receive() is safe from both. On Cortex-M this is a brief
//   __disable_irq() / __enable_irq() pair. On PC simulation it's a no-op.
//   poll() holds the critical section only for front()/pop(), then dispatches
//   outside it so on_receive() handlers run with interrupts enabled.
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
//       friend Router;  // grants etl::message_router access to private on_receive
//   private:
//       void on_receive(const TemperatureReading& msg) { ... }
//       void on_receive(const SetPoint& msg)           { ... }
//       void on_receive_unknown(const etl::imessage&)  { ... }
//   };

template <typename TDerived, size_t QUEUE_SIZE, typename... TMessages>
class ActiveObject : public etl::message_router<TDerived, TMessages...>
{
protected:
    // Exposed so derived classes can write "friend Router;" to grant
    // etl::message_router access to their private on_receive handlers.
    using Router = etl::message_router<TDerived, TMessages...>;

private:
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

    // Called by the message bus (or from ISR context) to deliver a message.
    // Instead of processing it now, we store it in a message_packet and push
    // it onto the queue. Processing is deferred until poll() is called from
    // the super-loop. Messages not in TMessages are silently ignored.
    //
    // The queue push is wrapped in a critical section (interrupt disable/enable)
    // following Samek's QP/C++ pattern: the queue protects itself, so callers
    // never need to think about whether they're in ISR or thread context.
    // On real hardware this is a brief __disable_irq() / __enable_irq() pair.
    // On PC simulation the critical section is a no-op.
    void receive(const etl::imessage& msg) override
    {
        if (!Packet::accepts(msg))
        {
            // Message type is not in the handled set — ignore silently.
        }
        else
        {
            bsp::CriticalSection cs;

            if (m_queue.full())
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
    //
    // Queue reads use a critical section to protect against an ISR pushing
    // a new message between front() and pop(). The critical section is held
    // only for the queue operations — dispatch (which calls on_receive)
    // runs outside the critical section so handlers can do real work without
    // extending the interrupt-disabled window.
    void poll()
    {
        while (true)
        {
            Packet packet;
            bool   hasMessage = false;

            {
                bsp::CriticalSection cs;

                if (!m_queue.empty())
                {
                    packet     = m_queue.front();
                    m_queue.pop();
                    hasMessage = true;
                }
            }

            if (!hasMessage)
            {
                break;
            }

            dispatch(packet);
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
