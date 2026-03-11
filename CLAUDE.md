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
src/messages/           # ETL message definitions (Phase 2+)
src/framework/          # ActiveObject base class (Phase 3+)
src/actors/             # Actor implementations (Phase 4+)
.vscode/                # VS Code build/debug config
```

## Architecture (Planned)
- **ActiveObject** base class: wraps `etl::message_router` + `etl::queue_mpmc_mutex` + `std::thread` with run-to-completion event loop
- Actors communicate via `etl::message_bus` — no shared state
- FSMs use `etl::fsm` for state management
- Target demo: Temperature Control System with Sensor, Controller, Actuator, and Display actors

## Conventions
- C++20 (or newer if useful — no restriction on standard version)
- ETL containers over STL where applicable (fixed-size, no heap)
- Keep embedded feel: use `bsp::` namespace for board-support-package simulation
- Console output shows actor activity and state transitions for learning/debugging
- Incremental phases: each phase should compile and run independently
