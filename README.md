# ActorPatternDemo

A C++20 learning project implementing Miro Samek's Active Object (Actor) pattern for embedded firmware using only the [Embedded Template Library (ETL)](https://github.com/ETLCPP/etl), without QP/C++ or another actor framework.

I put this together to work through the pattern in detail (queues, message passing, finite state machines, and ISR-to-actor handoffs) on a PC simulation before ever using it in a real embedded product.

## Architecture

- **ActiveObject (`src/framework/`):** Inherits `etl::message_router` (CRTP) and owns a fixed-size `etl::queue` (no heap allocation). Runs as a single-threaded, poll-based, run-to-completion event loop. Queue operations are guarded by `bsp::CriticalSection` so the queue protects itself across thread and ISR context.
- **MessageBus (`src/framework/MessageBus.h`):** Built on `etl::message_bus` so actors communicate purely through messages with no shared mutable state.
- **Finite State Machines:** Built with `etl::fsm` (see `ControllerFsm`).
- **Demo system (`src/objects/`):**
  - **Temperature control loop:** `Simulator`, `Controller`, `Heater`, and `Display` actors driven by a main super-loop that publishes `Tick` events and polls each actor in deterministic order.
  - **Interrupt/DMA-driven I2C bus:** `I2cBusManager` is an Active Object that exclusively owns the bus. On `Tick`, it kicks off a non-blocking simulated DMA transfer via `bsp::i2cStartDmaTransfer()`. When the simulated ISR fires, `etl::callback_service` dispatches to `onIsrCallback()`, which posts `I2cTransferComplete` into the bus manager's own queue. Concrete devices (`PressureSensor`, modeling the Honeywell HSC wire protocol) are plain classes implementing `II2cDevice` and injected via `addDevice()`.
- **PC Board Support Package (`src/bsp/`):** Simulates timing, console output, critical sections (where Cortex-M would disable/enable IRQs), and I2C DMA interrupts so everything runs and tests cleanly on desktop.

## Project Layout

```text
CMakeLists.txt       # C++20 config; fetches ETL 20.39.4 via FetchContent
CMakePresets.json    # Visual Studio 2022 presets for app and tests
src/
  main.cpp           # Wires up MessageBus, actors, sensors, and super-loop
  messages/          # ETL message definitions
  framework/         # ActiveObject base class, MessageBus, FSM helper, II2cDevice
  bsp/               # PC board-support simulation (timing, critical sections, I2C ISR)
  objects/           # Controller, Heater, Display, Simulator, I2cBusManager, PressureSensor
tests/               # GoogleTest unit tests (ActiveObject, MessageBus, I2cBusManager)
```

## Build & Test

Dependencies (ETL and GoogleTest) are fetched automatically by CMake via `FetchContent`.

Using the included Visual Studio 2022 presets:

```bash
cmake --preset default
cmake --build --preset default
./build/Debug/ActorPatternDemo.exe
```

Run the unit tests:

```bash
cmake --preset test
cmake --build --preset test
ctest --preset test
```

(On Linux/macOS or another compiler, standard `cmake -B build && cmake --build build && ctest --test-dir build` works as well.)
