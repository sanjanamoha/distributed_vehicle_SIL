cmake_minimum_required(VERSION 3.16)

project(VehicleCICDDemo LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Code coverage configuration

option(
    ENABLE_COVERAGE
    "Enable GCC code coverage"
    OFF
)

if(ENABLE_COVERAGE)

    add_compile_options(
        -O0
        -g
        --coverage
    )

    add_link_options(
        --coverage
    )

endif()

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


# Phase 2: Hardware Abstraction Layer

add_library(virtual_hal
    hal/radar_stub.cpp
    hal/actuator_stub.cpp
)

target_include_directories(virtual_hal PUBLIC
    hal
)

# Expose HAL interfaces to ECU libraries

target_include_directories(perception PUBLIC
    hal
)

target_include_directories(vehicle_control PUBLIC
    hal
)

# HAL unit and integration tests

add_executable(test_hal
    tests/test_hal.cpp
)

target_link_libraries(test_hal PRIVATE
    perception
    vehicle_control
    virtual_hal
    GTest::gtest_main
)

gtest_discover_tests(test_hal)


# ==========================================
# Phase 3: Distributed Embedded Architecture
# ==========================================

find_package(Threads REQUIRED)

# Linux ECU executable

add_executable(linux_ecu_sim
    linux_ecu/main.cpp
)

target_link_libraries(linux_ecu_sim PRIVATE
    perception
    virtual_hal
    Threads::Threads
)

# FreeRTOS configuration

add_library(freertos_config INTERFACE)

target_include_directories(freertos_config
    SYSTEM INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/rtos_ecu
)

set(FREERTOS_PORT "GCC_POSIX"
    CACHE STRING "" FORCE)

set(FREERTOS_HEAP "4"
    CACHE STRING "" FORCE)

# Download FreeRTOS kernel

include(FetchContent)

FetchContent_Declare(
    freertos_kernel

    GIT_REPOSITORY
        https://github.com/FreeRTOS/FreeRTOS-Kernel.git

    GIT_TAG V11.2.0

    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(freertos_kernel)

# FreeRTOS ECU executable

add_executable(rtos_ecu_sim
    rtos_ecu/main.cpp
)

target_link_libraries(rtos_ecu_sim PRIVATE
    vehicle_control
    virtual_hal
    freertos_kernel
    Threads::Threads
)

# Executable smoke tests

# add_test(
#     NAME LinuxECUSmokeTest
#     COMMAND linux_ecu_sim
# )

# add_test(
#     NAME FreeRTOSECUSmokeTest
#     COMMAND rtos_ecu_sim
# )

# set_tests_properties(
#     LinuxECUSmokeTest
#     FreeRTOSECUSmokeTest
#     PROPERTIES TIMEOUT 10
# )


# ==========================================
# Phase 4: Virtual CAN Communication
# ==========================================

# Virtual CAN driver

add_library(virtual_can
    hal/virtual_can.cpp
)

target_include_directories(virtual_can PUBLIC
    hal
    common
)

# Link CAN driver to both ECUs

target_link_libraries(linux_ecu_sim PRIVATE
    virtual_can
)

target_link_libraries(rtos_ecu_sim PRIVATE
    virtual_can
)

# CAN protocol unit tests

add_executable(test_can_messages
    tests/test_can_messages.cpp
)

target_include_directories(
    test_can_messages PRIVATE
    common
)

target_link_libraries(
    test_can_messages PRIVATE
    GTest::gtest_main
)

gtest_discover_tests(test_can_messages)

# Virtual CAN integration testing

option(
    ENABLE_CAN_INTEGRATION
    "Enable virtual CAN integration tests"
    OFF
)

if(ENABLE_CAN_INTEGRATION)

    find_package(Python3 REQUIRED
        COMPONENTS Interpreter
    )

    add_test(
        NAME CANIntegrationTest

        COMMAND
            ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_can_integration.py
            $<TARGET_FILE_DIR:linux_ecu_sim>
    )

    set_tests_properties(
        CANIntegrationTest
        PROPERTIES TIMEOUT 20
    )

endif()


# ==========================================
# Phase 5: System Level SIL Testing
# ==========================================

if(ENABLE_CAN_INTEGRATION)

    # System level tests

    foreach(SCENARIO
        clear_road
        obstacle_detected
        obstacle_removed
    )

        add_test(
            NAME SIL_${SCENARIO}

            COMMAND
                ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_system.py
                $<TARGET_FILE_DIR:linux_ecu_sim>
                ${SCENARIO}
        )

        set_tests_properties(
            SIL_${SCENARIO}
            PROPERTIES
                TIMEOUT 20
                LABELS "system"
                RESOURCE_LOCK virtual_can_bus
        )

    endforeach()

    # Fault injection tests

    foreach(SCENARIO
        radar_failure
        communication_loss
        invalid_can_message
    )

        add_test(
            NAME FI_${SCENARIO}

            COMMAND
                ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_system.py
                $<TARGET_FILE_DIR:linux_ecu_sim>
                ${SCENARIO}
        )

        set_tests_properties(
            FI_${SCENARIO}
            PROPERTIES
                TIMEOUT 20
                LABELS "fault_injection"
                RESOURCE_LOCK virtual_can_bus
        )

    endforeach()

    # Prevent simultaneous access to the same
    # virtual CAN bus during parallel testing

    set_tests_properties(
        CANIntegrationTest
        PROPERTIES
            RESOURCE_LOCK virtual_can_bus
    )

endif()