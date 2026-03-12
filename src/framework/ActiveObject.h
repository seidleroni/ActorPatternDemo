#ifndef ACTIVE_OBJECT_H
#define ACTIVE_OBJECT_H

#include <atomic>
#include <cstdint>
#include <cstring>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <thread>

#include "etl/message_router.h"
#include "etl/queue_mpmc_mutex.h"

// ActiveObject wraps any etl::imessage_router with its own thread and queue,
// implementing the Active Object (Actor) pattern via composition.
//
// Template parameters:
//   QUEUE_SIZE  — fixed capacity of the internal message queue
//   TMessages   — concrete message types this ActiveObject can enqueue
//
// Messages are stored as raw bytes in a fixed-size buffer (no heap, no variant).
// On dequeue the buffer is reinterpreted as etl::imessage and forwarded to the
// wrapped router, which already knows how to dispatch by message ID.

template <size_t QUEUE_SIZE, typename... TMessages>
class ActiveObject : public etl::imessage_router
{
private:
    // Maximum size of any message this ActiveObject handles.
    static constexpr size_t MAX_MSG_SIZE = std::max({sizeof(TMessages)...});

    // Alignment requirement for the buffer.
    static constexpr size_t MAX_MSG_ALIGN = std::max({alignof(TMessages)...});

    // Static lookup table: message ID -> size in bytes.
    // Built via pack expansion (no fold expressions).
    struct MsgInfo
    {
        etl::message_id_t id;
        size_t            size;
    };

    static constexpr MsgInfo MSG_TABLE[] = {
        {TMessages::ID, sizeof(TMessages)}...
    };

    static constexpr size_t MSG_TABLE_SIZE = sizeof...(TMessages);

    // Fixed-size envelope that holds any message as raw bytes.
    struct Envelope
    {
        alignas(MAX_MSG_ALIGN) uint8_t data[MAX_MSG_SIZE];
        size_t size;
    };

public:
    // router_id: unique ID for bus subscription (must differ from wrapped router's ID)
    // router:    the real message_router that does the actual message handling
    ActiveObject(etl::message_router_id_t router_id, etl::imessage_router& router)
        : etl::imessage_router(router_id)
        , router_(router)
        , running_(false)
    {
    }

    ~ActiveObject()
    {
        stop();
    }

    // Non-copyable, non-movable
    ActiveObject(const ActiveObject&) = delete;
    ActiveObject& operator=(const ActiveObject&) = delete;
    ActiveObject(ActiveObject&&) = delete;
    ActiveObject& operator=(ActiveObject&&) = delete;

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

            // Drain remaining messages after thread exits
            Envelope env;
            while (queue_.pop(env))
            {
                dispatch(env);
            }
        }
    }

    // --- etl::imessage_router interface ---

    void receive(const etl::imessage& msg) override
    {
        const etl::message_id_t id = msg.get_message_id();

        // Look up the concrete message size from the static table.
        for (size_t i = 0; i < MSG_TABLE_SIZE; ++i)
        {
            if (MSG_TABLE[i].id == id)
            {
                Envelope env;
                env.size = MSG_TABLE[i].size;
                std::memcpy(env.data, &msg, env.size);

                if (!queue_.push(env))
                {
                    std::cout << "[ActiveObject " << get_message_router_id()
                              << "] Queue full, dropped message id: " << int(id) << "\n";
                }
                cv_.notify_one();
                return;
            }
        }

        std::cout << "[ActiveObject " << get_message_router_id()
                  << "] Unhandled message id: " << int(id) << "\n";
    }

    void receive(etl::message_router_id_t /*dest_id*/,
                 const etl::imessage& msg) override
    {
        receive(msg);
    }

    using etl::imessage_router::accepts;

    bool accepts(etl::message_id_t id) const override
    {
        return router_.accepts(id);
    }

    bool is_null_router() const override  { return false; }
    bool is_producer() const override     { return false; }
    bool is_consumer() const override     { return true; }

private:
    void dispatch(const Envelope& env)
    {
        // The buffer contains a valid copy of the original message object,
        // including the etl::imessage base (which carries the message ID).
        const auto& msg = reinterpret_cast<const etl::imessage&>(env.data);
        router_.receive(msg);
    }

    void run()
    {
        while (running_.load())
        {
            // Drain all available messages
            Envelope env;
            while (queue_.pop(env))
            {
                dispatch(env);
            }

            // Wait for new messages or shutdown
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this] {
                return !queue_.empty() || !running_.load();
            });
        }
    }

    etl::imessage_router& router_;
    etl::queue_mpmc_mutex<Envelope, QUEUE_SIZE> queue_;
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::atomic<bool> running_;
};

#endif // ACTIVE_OBJECT_H
