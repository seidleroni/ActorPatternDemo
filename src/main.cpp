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

    std::cout << "=== Active Object Pattern Demo ===\n";
    std::cout << "Each actor runs on its own thread with a message queue.\n";
    std::cout << "Press Ctrl+C to exit\n\n";

    // Actors: each is an etl::message_router that handles specific message types.
    Controller controller(1);
    Display    display(2);
    Actuator   actuator(3);

    // ActiveObjects: wrap each actor with its own thread and queue.
    // Template args: <queue depth, accepted message types...>
    // Constructor args: (bus router ID, wrapped actor)
    ActiveObject<8, TemperatureReading, SetPoint>    ao_controller(10, controller);
    ActiveObject<8, TemperatureReading, StatusUpdate> ao_display(20, display);
    ActiveObject<8, HeaterCommand>                    ao_actuator(30, actuator);

    // The bus routes messages to ActiveObjects, which enqueue asynchronously.
    etl::message_bus<4> bus;
    bus.subscribe(ao_controller);
    bus.subscribe(ao_display);
    bus.subscribe(ao_actuator);

    ao_controller.start();
    ao_display.start();
    ao_actuator.start();

    // Bang-bang temperature control simulation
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

        // Only publish HeaterCommand on state change
        bool should_heat = simulated_temp_C < target_C;
        if (should_heat != heater_on)
        {
            heater_on = should_heat;
            bus.receive(HeaterCommand(heater_on));
        }

        bus.receive(StatusUpdate(simulated_temp_C, target_C, heater_on));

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

    ao_controller.stop();
    ao_display.stop();
    ao_actuator.stop();

    std::cout << "Shutdown complete.\n";
    return 0;
}
