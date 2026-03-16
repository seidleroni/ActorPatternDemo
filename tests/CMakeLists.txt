include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)

# Required for MSVC: use shared CRT to avoid link conflicts
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

add_executable(ActiveObjectTests
    ActiveObjectTest.cpp
    MessageBusTest.cpp
    I2cBusManagerTest.cpp
    ${CMAKE_SOURCE_DIR}/src/bsp/bsp_i2c.cpp
)

target_include_directories(ActiveObjectTests PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(ActiveObjectTests PRIVATE etl::etl GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(ActiveObjectTests)
