#ifndef ACTIVE_OBJECT_H
#define ACTIVE_OBJECT_H

#include <atomic>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <thread>
#include <variant>

#include "etl/message_router.h"
#include "etl/queue_mpmc_mutex.h"

// ActiveObject wraps any etl::imessage_router with its own thread and queue,
// implementing the Active Object (Actor) pattern via composition.
//
// Template parameters:
//   QUEUE_SIZE  — fixed capacity of the internal message queue
//   TMessages   — concrete message types this ActiveObject can enqueue
//
// The class itself implements etl::imessage_router so it can be subscribed to
// an etl::message_bus. When the bus calls receive(), the message is copied into
// the queue (by value, as a variant) and the worker thread is notified. The
// worker drains the queue and forwards each message to the wrapped router.

template <size_t QUEUE_SIZE, typename... TMessages>
class ActiveObject : public etl::imessage_router
{
public:
    using Variant = std::variant<std::monostate, TMessages...>;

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
            Variant item;
            while (queue_.pop(item))
            {
                dispatch(item);
            }
        }
    }

    // --- etl::imessage_router interface ---

    void receive(const etl::imessage& msg) override
    {
        // Fold expression: try each concrete type until one matches
        bool enqueued = (try_enqueue<TMessages>(msg) || ...);
        if (!enqueued)
        {
            std::cout << "[ActiveObject " << get_message_router_id()
                      << "] Unhandled message id: " << int(msg.get_message_id()) << "\n";
        }
    }

    void receive(etl::message_router_id_t /*dest_id*/,
                 const etl::imessage& msg) override
    {
        // Addressed receive — just forward to unaddressed version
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
    template <typename T>
    bool try_enqueue(const etl::imessage& msg)
    {
        if (msg.get_message_id() == T::ID)
        {
            Variant v{static_cast<const T&>(msg)};
            if (!queue_.push(v))
            {
                std::cout << "[ActiveObject " << get_message_router_id()
                          << "] Queue full, dropped message id: "
                          << int(msg.get_message_id()) << "\n";
            }
            cv_.notify_one();
            return true;
        }
        return false;
    }

    void dispatch(Variant& item)
    {
        std::visit([this](const auto& msg) {
            using T = std::decay_t<decltype(msg)>;
            if constexpr (!std::is_same_v<T, std::monostate>)
                router_.receive(msg);
        }, item);
    }

    void run()
    {
        while (running_.load())
        {
            // Drain all available messages
            Variant item;
            while (queue_.pop(item))
            {
                dispatch(item);
            }

            // Wait for new messages or shutdown
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this] {
                return !queue_.empty() || !running_.load();
            });
        }
    }

    etl::imessage_router& router_;
    etl::queue_mpmc_mutex<Variant, QUEUE_SIZE> queue_;
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::atomic<bool> running_;
};

#endif // ACTIVE_OBJECT_H
