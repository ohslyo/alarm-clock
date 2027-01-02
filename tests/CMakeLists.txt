cmake_minimum_required(VERSION 3.14)

project(alarm-clock-host-tests LANGUAGES C CXX)

include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(alarm_clock_host_tests
    test_smoke.cpp
    test_sht41.cpp
    test_clock_time.cpp
    test_holiday_logic.cpp
    ../sht41_math.c
    ../clock_time.c
    ../holiday_logic.c
)

target_link_libraries(alarm_clock_host_tests PRIVATE GTest::gtest_main)

target_include_directories(alarm_clock_host_tests PRIVATE ${CMAKE_CURRENT_LIST_DIR}/..)

include(GoogleTest)
gtest_discover_tests(alarm_clock_host_tests)
