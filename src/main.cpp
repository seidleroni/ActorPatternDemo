#include <csignal>

#include "bsp/bsp.h"
#include "framework/MessageBus.h"
#include "objects/Controller.h"
#include "objects/Display.h"
#include "objects/Heater.h"
#include "objects/Simulator.h"
#include "messages/messages.h"

// Set to false by signal_handler on Ctrl+C (SIGINT), which causes the main
// loop to exit cleanly.
volatile bool g_running = true;

// Called by the OS when the user presses Ctrl+C.
void signal_handler(int /*signum*/)
{
    g_running = false;
}

int main()
{
    std::signal(SIGINT, signal_handler);

    bsp::printf("=== Active Object Pattern Demo ===\n");
    bsp::printf("Single-threaded poll-based super-loop.\n");
    bsp::printf("Press Ctrl+C to exit\n\n");

    enum RouterId : etl::message_router_id_t
    {
        ROUTER_CONTROLLER = 1,
        ROUTER_DISPLAY,
        ROUTER_HEATER,
        ROUTER_SIM_SENSOR,
        NUM_MESSAGE_ROUTERS  // always last — used as the bus subscriber capacity
    };

    MessageBus<NUM_MESSAGE_ROUTERS> bus;

    Controller controller(ROUTER_CONTROLLER, bus);
    Display    display(ROUTER_DISPLAY);
    Heater     heater(ROUTER_HEATER);
    Simulator  sim(ROUTER_SIM_SENSOR, bus, 22.0f);

    bus.addSubscriber(controller);
    bus.addSubscriber(display);
    bus.addSubscriber(heater);
    bus.addSubscriber(sim);

    bool first_tick = true;

    while (g_running)
    {
        if (first_tick)
        {
            bus.publish(SetPoint(25.0f));
            first_tick = false;
        }

        bus.publish(Tick{});
        sim.poll();          // advances physics, publishes TemperatureReading
        controller.poll();   // processes TemperatureReading → publishes HeaterCommand/StatusUpdate
        heater.poll();       // processes HeaterCommand → FSM transition
        display.poll();      // processes TemperatureReading + StatusUpdate → prints

        std::fflush(stdout);
        bsp::sleep_ms(1000);
    }

    bsp::printf("\nShutdown complete.\n");
    return 0;
}
