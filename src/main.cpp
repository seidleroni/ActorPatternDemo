#include <chrono>
#include <iostream>
#include <thread>

#include "etl/message_bus.h"
#include "actors/Actuator.h"
#include "actors/Controller.h"
#include "actors/Display.h"
#include "messages/messages.h"

int main()
{
    std::cout << "=== Phase 2: ETL Message Routing Demo ===\n";
    std::cout << "Press Ctrl+C to exit\n\n";

    // Each actor is an etl::message_router. The integer argument is a unique
    // router ID that the message bus uses to tell subscribers apart.
    Controller controller(1);
    Display    display(2);
    Actuator   actuator(3);

    // The message bus is the central hub. The template argument (4) is the
    // maximum number of subscribers it can hold — fixed at compile time (no heap).
    etl::message_bus<4> bus;
    bus.subscribe(controller);
    bus.subscribe(display);
    bus.subscribe(actuator);

    // Simulation state — represents what a real sensor and BSP would provide.
    float simulated_temp_C = 22.0f;  // starting temperature
    float target_C         = 25.0f;  // desired temperature
    bool  heater_on        = false;
    int   tick             = 0;

    while (true)
    {
        std::cout << "--- tick " << tick << " ---\n";

        // Publish a sensor reading. The bus routes this to every subscriber
        // that declared TemperatureReading in its template parameter list
        // (Controller and Display).
        bus.receive(TemperatureReading(simulated_temp_C));

        // Publish the set point once at startup so the Controller knows
        // what temperature to aim for.
        if (tick == 0)
        {
            bus.receive(SetPoint(target_C));
        }

        // Bang-bang control: turn the heater on when below target, off when at/above.
        // Only publish a HeaterCommand when the state actually changes, to avoid
        // flooding the bus with redundant messages.
        bool should_heat = simulated_temp_C < target_C;
        if (should_heat != heater_on)
        {
            heater_on = should_heat;
            bus.receive(HeaterCommand(heater_on));  // routed to Actuator only
        }

        // Publish a full status snapshot each tick. Routed to Display only.
        bus.receive(StatusUpdate(simulated_temp_C, target_C, heater_on));

        // Advance the simulation: heating raises temp 0.5 C/tick,
        // cooling drops it 0.2 C/tick toward ambient.
        if (heater_on)
            simulated_temp_C += 0.5f;
        else
            simulated_temp_C -= 0.2f;

        ++tick;

        // Flush stdout so output appears immediately rather than buffered in bursts.
        std::cout << std::flush;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    return 0;
}
