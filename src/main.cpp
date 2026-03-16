#include <csignal>

#include "bsp/bsp.h"
#include "bsp/bsp_i2c.h"
#include "framework/MessageBus.h"
#include "objects/Controller.h"
#include "objects/Display.h"
#include "objects/Heater.h"
#include "objects/Simulator.h"
#include "objects/I2cBusManager.h"
#include "objects/PressureSensor.h"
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
        ROUTER_I2C_BUS,
        NUM_MESSAGE_ROUTERS  // always last — used as the bus subscriber capacity
    };

    MessageBus<NUM_MESSAGE_ROUTERS> bus;

    Controller controller(ROUTER_CONTROLLER, bus);
    Display    display(ROUTER_DISPLAY);
    Heater     heater(ROUTER_HEATER);
    Simulator sim(ROUTER_SIM_SENSOR, bus, 22.0f);

    // Pressure sensors — plain classes, NOT Active Objects.
    // They implement II2cDevice and get registered with the bus manager.
    // On real hardware you'd configure the actual I2C address and range here.
    PressureSensor pressureP1(0x28, PRESSURE_P1, 0.0f, 15.0f, 14.7f, 0.003f);
    PressureSensor pressureP2(0x36, PRESSURE_P2, 0.0f, 15.0f, 14.2f, -0.005f);

    // I2C Bus Manager — the Active Object that owns the bus.
    // Devices are injected; the manager doesn't know what's on the bus.
    I2cBusManager<4> i2cBus(ROUTER_I2C_BUS, bus);
    i2cBus.addDevice(pressureP1);
    i2cBus.addDevice(pressureP2);

    bus.addSubscriber(controller);
    bus.addSubscriber(display);
    bus.addSubscriber(heater);
    bus.addSubscriber(sim);
    bus.addSubscriber(i2cBus);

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
        i2cBus.poll();       // processes Tick → starts DMA for first device (non-blocking)

        // Simulate ISR firing after each DMA transfer completes.
        // On real hardware this loop does NOT exist — the NVIC fires
        // I2C1_EV_IRQHandler asynchronously when DMA completes.
        // In our single-threaded simulation, we explicitly trigger each ISR
        // then let the bus manager process the result (which may start the
        // next device's transfer). The loop services all devices within one tick.
        while (bsp::i2cTransferPending())
        {
            bsp::simulateI2cInterrupt();  // ISR fires → posts I2cTransferComplete
            i2cBus.poll();                // processes result → may start next device
        }

        controller.poll();   // processes TemperatureReading → publishes HeaterCommand/StatusUpdate
        heater.poll();       // processes HeaterCommand → FSM transition
        display.poll();      // processes TemperatureReading + StatusUpdate + PressureReading → prints

        std::fflush(stdout);
        bsp::sleep_ms(1000);
    }

    bsp::printf("\nShutdown complete.\n");
    return 0;
}
