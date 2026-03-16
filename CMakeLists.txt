cmake_minimum_required(VERSION 3.20)
project(ActorPatternDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Fetch ETL from GitHub
include(FetchContent)
FetchContent_Declare(
    etl
    GIT_REPOSITORY https://github.com/ETLCPP/etl.git
    GIT_TAG        20.39.4
)
FetchContent_MakeAvailable(etl)

add_executable(ActorPatternDemo
    src/main.cpp
    src/bsp/bsp_i2c.cpp
    src/objects/Controller.cpp
    src/objects/ControllerFsm.cpp
    src/objects/Display.cpp
    src/objects/Heater.cpp
    src/objects/PressureSensor.cpp
    src/objects/Simulator.cpp
)
target_include_directories(ActorPatternDemo PRIVATE src)
target_link_libraries(ActorPatternDemo PRIVATE etl::etl)

option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
