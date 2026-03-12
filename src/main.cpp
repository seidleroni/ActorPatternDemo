#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <thread>

#include "etl/message_router.h"
#include "framework/MessageBus.h"
#include "objects/Actuator.h"
#include "objects/Controller.h"
#include "objects/Display.h"
#include "messages/messages.h"

// Set to false by signal_handler on Ctrl+C (SIGINT), which causes the main
// loop to exit cleanly. atomic ensures the main thread always sees the update.
std::atomic<bool> g_running{true};

// Called by the OS when the user presses Ctrl+C.
void signal_handler(int /*signum*/)
{
    g_running.store(false);
}

int main()
{
    // Register signal_handler so Ctrl+C triggers a clean shutdown
    // instead of killing the process immediately.
    std::signal(SIGINT, signal_handler);

    std::cout << "=== Active Object Pattern Demo ===\n";
    std::cout << "Each actor runs on its own thread with a message queue.\n";
    std::cout << "Press Ctrl+C to exit\n\n";

    enum RouterId : etl::message_router_id_t
    {
        ROUTER_CONTROLLER = 1,
        ROUTER_DISPLAY,
        ROUTER_ACTUATOR,
        NUM_MESSAGE_ROUTERS  // always last — used as the bus subscriber capacity
    };

    Controller controller(ROUTER_CONTROLLER);
    Display    display(ROUTER_DISPLAY);
    Actuator   actuator(ROUTER_ACTUATOR);

    MessageBus<NUM_MESSAGE_ROUTERS> bus;
    bus.addSubscriber(controller);
    bus.addSubscriber(display);
    bus.addSubscriber(actuator);

    controller.start();
    display.start();
    actuator.start();

    // Bang-bang temperature control simulation
    float simulated_temp_C = 22.0f;
    float target_C         = 25.0f;
    bool  heater_on        = false;
    int   tick             = 0;

    while (g_running.load())
    {
        std::cout << "\n--- tick " << tick << " ---\n";

        bus.publish(TemperatureReading(simulated_temp_C));

        if (tick == 0)
        {
            bus.publish(SetPoint(target_C));
        }

        // Only publish HeaterCommand on state change
        bool should_heat = simulated_temp_C < target_C;
        if (should_heat != heater_on)
        {
            heater_on = should_heat;
            bus.publish(HeaterCommand(heater_on));
        }

        bus.publish(StatusUpdate(simulated_temp_C, target_C, heater_on));

        // Advance simulation: +0.5 C/tick heating, -0.2 C/tick cooling
        if (heater_on)
            simulated_temp_C += 0.5f;
        else
            simulated_temp_C -= 0.2f;

        ++tick;

        std::cout << std::flush;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "\nShutting down...\n";

    controller.stop();
    display.stop();
    actuator.stop();

    std::cout << "Shutdown complete.\n";
    return 0;
}
