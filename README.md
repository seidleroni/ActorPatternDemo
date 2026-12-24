# ActorPatternDemo

A C++20 learning project where I tried out Miro Samek's Active Object (Actor) pattern using only the [Embedded Template Library (ETL)](https://github.com/ETLCPP/etl), without pulling in QP/C++ or another framework.

I wanted to get hands-on with how the pattern actually works before ever using it in a real embedded product. Everything runs on a PC as a simple simulation of an embedded system.

## What's in here

- **Active Objects & Message Bus (`src/framework/`):** Fixed-size queues (no heap allocation) and a message bus so actors talk by passing messages instead of sharing state, plus a basic finite state machine setup.
- **Simulated system (`src/objects/`):** A temperature control loop (simulator, controller, heater, and display) alongside an interrupt/DMA-style I2C bus manager reading simulated pressure sensors.
- **PC board-support layer (`src/bsp/`):** Stubs out timing, critical sections, and I2C interrupts so the whole thing runs and tests on desktop.
- **Unit tests (`tests/`):** GoogleTest coverage for the core actor, message bus, and I2C bus manager pieces.

## Build & test

CMake fetches ETL and GoogleTest automatically. With Visual Studio 2022:

```bash
cmake --preset default
cmake --build --preset default
./build/Debug/ActorPatternDemo.exe
```

To run the tests:

```bash
cmake --preset test
cmake --build --preset test
ctest --preset test
```
