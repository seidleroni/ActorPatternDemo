#ifndef ACTIVE_OBJECT_H
#define ACTIVE_OBJECT_H

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <mutex>
#include <thread>

#include "etl/message_router.h"
#include "etl/queue_mpmc_mutex.h"

// ActiveObject is the base class for all active objects in this system.
// It combines message handling (via etl::message_router CRTP) with its own
// thread and queue, so each object processes messages asynchronously.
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
        , running_(false)
    {
    }

    ~ActiveObject()
    {
        stop();
    }

    ActiveObject(const ActiveObject&)            = delete;
    ActiveObject& operator=(const ActiveObject&) = delete;
    ActiveObject(ActiveObject&&)                 = delete;
    ActiveObject& operator=(ActiveObject&&)      = delete;

    void start()
    {
        running_.store(true);
        thread_ = std::thread(&ActiveObject::run, this);
    }

    void stop()
    {
        if (running_.exchange(false))
        {
            cv_.notify_one();
            if (thread_.joinable())
                thread_.join();

            // Drain any messages that arrived before shutdown
            Envelope env;
            while (queue_.pop(env))
                dispatch(env);
        }
    }

    // Intercepts the bus delivery: copies the message into the queue and
    // returns immediately. The worker thread handles it asynchronously.
    void receive(const etl::imessage& msg) override
    {
        const etl::message_id_t id = msg.get_message_id();

        for (size_t i = 0; i < MSG_TABLE_SIZE; ++i)
        {
            if (MSG_TABLE[i].id == id)
            {
                Envelope env;
                env.size = MSG_TABLE[i].size;
                std::memcpy(env.data, &msg, env.size);

                if (!queue_.push(env))
                {
                    std::cout << "[ActiveObject " << this->get_message_router_id()
                              << "] Queue full, dropped message id: " << int(id) << "\n";
                }
                cv_.notify_one();
                return;
            }
        }

        std::cout << "[ActiveObject " << this->get_message_router_id()
                  << "] Unhandled message id: " << int(id) << "\n";
    }

    void receive(etl::message_router_id_t /*dest_id*/,
                 const etl::imessage& msg) override
    {
        receive(msg);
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

    void run()
    {
        while (running_.load())
        {
            Envelope env;
            while (queue_.pop(env))
                dispatch(env);

            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this] {
                return !queue_.empty() || !running_.load();
            });
        }
    }

    etl::queue_mpmc_mutex<Envelope, QUEUE_SIZE> queue_;
    std::thread                                 thread_;
    std::mutex                                  mutex_;
    std::condition_variable                     cv_;
    std::atomic<bool>                           running_;
};

#endif // ACTIVE_OBJECT_H
