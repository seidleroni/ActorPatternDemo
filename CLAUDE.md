# ActorPatternDemo

## What This Is
A C++ learning project demonstrating Miro Samek's Active Object (Actor) pattern using the ETL (Embedded Template Library). Runs on Windows PC, emulating an embedded system with console output. **No QP/C++ or Samek frameworks** — only ETL primitives.

## Build

### VS Code (recommended)
Open the folder in VS Code with CMake Tools extension installed. It auto-configures on open using the `default` preset (VS 2022 generator). Use F5 to build + debug.

### CLI (from Git Bash)
```bash
CMAKE="/c/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
"$CMAKE" --preset default
"$CMAKE" --build --preset default
./build/Debug/ActorPatternDemo.exe
```
- Toolchain: MSVC (Visual Studio 2022 Community)
- CMake is not on PATH; use the full path above

## Dependencies
- **ETL 20.39.4** — fetched automatically via CMake FetchContent from https://github.com/ETLCPP/etl.git
- No other external dependencies

## Project Structure
```
CMakeLists.txt          # Build config, FetchContent for ETL
src/main.cpp            # Entry point
src/messages/           # ETL message definitions
src/framework/          # ActiveObject base class, MessageBus + IMessageBus, FsmState helper
src/objects/            # Concrete ActiveObject implementations
.vscode/                # VS Code build/debug config
```

## Architecture
- **ActiveObject** base class: inherits `etl::message_router` (CRTP) + owns `etl::queue` — single-threaded, poll-based run-to-completion event loop
- Objects communicate via `etl::message_bus` — no shared state
- FSMs use `etl::fsm` for state management
- Main super-loop publishes `Tick`, then polls each actor in deterministic order
- Demo: Temperature Control System with Simulator, Controller, Heater, and Display actors

## Conventions
- C++20 (or newer if useful — no restriction on standard version)
- ETL containers over STL where applicable (fixed-size, no heap)
- Keep embedded feel: use `bsp::` namespace for board-support-package simulation
- Console output shows object activity and state transitions for learning/debugging
- Member variables use `m_` prefix (e.g. `m_queue`, `m_bus`)
- Constants and enum values use ALL_CAPS (e.g. `IDLE`, `MSG_TICK`, `DEADBAND`)
- Maximum one `return` statement per function — use a local result variable instead of early returns
- Use `#pragma once` instead of `#ifndef`/`#define` include guards
