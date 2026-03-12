#include <atomic>
#include <csignal>

#include "bsp/bsp.h"
#include "etl/message_router.h"
#include "framework/MessageBus.h"
#include "objects/Controller.h"
#include "objects/Display.h"
#include "objects/Heater.h"
#include "messages/messages.h"

// Set to false by signal_handler on Ctrl+C (SIGINT), which causes the main
// loop to exit cleanly. atomic ensures the main thread always sees the update.
std::atomic<bool> g_running{true};

// Called by the OS when the user presses Ctrl+C.
void signal_handler(int /*signum*/)
{
    g_running.store(false);
}

// ---------------------------------------------------------------------------
// SimSensor — non-threaded router that snoops HeaterCommand from the bus
// to update the physics simulation in main().
// ---------------------------------------------------------------------------
class SimSensor : public etl::message_router<SimSensor, HeaterCommand>
{
public:
    bool heater_on = false;

    using message_router::message_router;

    void on_receive(const HeaterCommand& msg)     { heater_on = msg.enable; }
    void on_receive_unknown(const etl::imessage&) {}
};

int main()
{
    // Register signal_handler so Ctrl+C triggers a clean shutdown
    // instead of killing the process immediately.
    std::signal(SIGINT, signal_handler);

    bsp::printf("=== Active Object Pattern Demo ===\n");
    bsp::printf("Controller HFSM + Heater FSM, event-driven.\n");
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
    SimSensor  sim(ROUTER_SIM_SENSOR);

    bus.addSubscriber(controller);
    bus.addSubscriber(display);
    bus.addSubscriber(heater);
    bus.addSubscriber(sim);

    controller.start();
    display.start();
    heater.start();

    // Publish initial setpoint — Controller transitions Idle → Active/Heating.
    float temp = 22.0f;
    bus.publish(SetPoint(25.0f));

    while (g_running.load())
    {
        bus.publish(TemperatureReading(temp));

        // Advance physics: +0.5 C/tick heating, -0.2 C/tick cooling
        temp += sim.heater_on ? 0.5f : -0.2f;

        std::fflush(stdout);
        bsp::sleep_ms(1000);
    }

    bsp::printf("\nShutting down...\n");

    controller.stop();
    display.stop();
    heater.stop();

    bsp::printf("Shutdown complete.\n");
    return 0;
}
