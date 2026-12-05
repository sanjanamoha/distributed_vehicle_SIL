cmake_minimum_required(VERSION 3.16)

project(VehicleCICDDemo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Linux ECU library
add_library(perception
    linux_ecu/perception.cpp
)

target_include_directories(perception PUBLIC
    linux_ecu
)

# RTOS ECU library
add_library(vehicle_control
    rtos_ecu/vehicle_control.cpp
)

target_include_directories(vehicle_control PUBLIC
    rtos_ecu
)

# Enable unit testing
enable_testing()

find_package(GTest REQUIRED)

# Linux ECU unit tests
add_executable(test_perception
    tests/test_perception.cpp
)

target_link_libraries(test_perception PRIVATE
    perception
    GTest::gtest_main
)

# RTOS ECU unit tests
add_executable(test_vehicle_control
    tests/test_vehicle_control.cpp
)

target_link_libraries(test_vehicle_control PRIVATE
    vehicle_control
    GTest::gtest_main
)

# Register GoogleTest cases with CTest
include(GoogleTest)

gtest_discover_tests(test_perception)
gtest_discover_tests(test_vehicle_control)
