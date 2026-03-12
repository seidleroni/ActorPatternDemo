#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <thread>

#include "etl/message_bus.h"
#include "actors/Actuator.h"
#include "actors/Controller.h"
#include "actors/Display.h"
#include "framework/ActiveObject.h"
#include "messages/messages.h"

std::atomic<bool> g_running{true};

void signal_handler(int /*signum*/)
{
    g_running.store(false);
}

int main()
{
    std::signal(SIGINT, signal_handler);

    std::cout << "=== Phase 3: Active Object Pattern Demo ===\n";
    std::cout << "Each actor runs on its own thread with a message queue.\n";
    std::cout << "Press Ctrl+C to exit\n\n";

    // Raw actors — unchanged from Phase 2.
    Controller controller(1);
    Display    display(2);
    Actuator   actuator(3);

    // Wrap each actor in an ActiveObject (composition, not inheritance).
    // Template args: queue size, then the concrete message types to accept.
    // Constructor args: unique router ID (different from the inner router), inner router ref.
    ActiveObject<8, TemperatureReading, SetPoint>    ao_controller(10, controller);
    ActiveObject<8, TemperatureReading, StatusUpdate> ao_display(20, display);
    ActiveObject<8, HeaterCommand>                    ao_actuator(30, actuator);

    // Subscribe the ActiveObjects (not the raw actors) to the bus.
    etl::message_bus<4> bus;
    bus.subscribe(ao_controller);
    bus.subscribe(ao_display);
    bus.subscribe(ao_actuator);

    // Start worker threads.
    ao_controller.start();
    ao_display.start();
    ao_actuator.start();

    // Simulation state
    float simulated_temp_C = 22.0f;
    float target_C         = 25.0f;
    bool  heater_on        = false;
    int   tick             = 0;

    while (g_running.load())
    {
        std::cout << "\n--- tick " << tick << " ---\n";

        bus.receive(TemperatureReading(simulated_temp_C));

        if (tick == 0)
        {
            bus.receive(SetPoint(target_C));
        }

        bool should_heat = simulated_temp_C < target_C;
        if (should_heat != heater_on)
        {
            heater_on = should_heat;
            bus.receive(HeaterCommand(heater_on));
        }

        bus.receive(StatusUpdate(simulated_temp_C, target_C, heater_on));

        if (heater_on)
            simulated_temp_C += 0.5f;
        else
            simulated_temp_C -= 0.2f;

        ++tick;

        std::cout << std::flush;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "\nShutting down...\n";

    // Stop all active objects (joins worker threads, drains queues).
    ao_controller.stop();
    ao_display.stop();
    ao_actuator.stop();

    std::cout << "Shutdown complete.\n";
    return 0;
}
