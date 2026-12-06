#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <string>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "vehicle_control.h"
#include "actuator_stub.h"
#include "virtual_can.h"
#include "can_messages.h"

static QueueHandle_t accelerationQueue = nullptr;

static ActuatorStub actuator;
static VirtualCAN can;

static constexpr float CONTROL_DT = 0.1f;

static constexpr float SAFE_BRAKING = -5.0f;

static size_t numRequests = 7;

// Task 1: CAN reception

void canReceiveTask(void* parameters)
{
    CANMessages::Frame frame{};
    float acceleration = 0.0f;

    while (true)
    {
        if (can.receive(frame))
        {
            if (CANMessages::decodeAcceleration(
                    frame, acceleration))
            {
                BaseType_t result = xQueueSend(
                    accelerationQueue,
                    &acceleration,
                    pdMS_TO_TICKS(100));

                configASSERT(result == pdPASS);
            }
            else
            {
                std::printf(
                    "[FreeRTOS ECU] Invalid CAN frame rejected\n");

                std::fflush(stdout);
            }
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}

// Task 2: Vehicle control

void vehicleControlTask(void* parameters)
{
    float velocity = 0.0f;
    float request = 0.0f;

    for (size_t i = 0; i < numRequests; ++i)
    {
        TickType_t timeout =
            pdMS_TO_TICKS(i == 0 ? 5000 : 500);

        BaseType_t result = xQueueReceive(
            accelerationQueue,
            &request,
            timeout);

        // Communication watchdog

        if (result != pdPASS)
        {
            applyControl(actuator, SAFE_BRAKING);

            velocity = updateVelocity(
                velocity,
                actuator.getAppliedAcceleration(),
                CONTROL_DT);

            std::printf(
                "[FreeRTOS ECU] FAULT: CAN_TIMEOUT\n");

            std::printf(
                "[FreeRTOS ECU] FALLBACK:"
                " Request: %.1f m/s^2"
                " | Throttle: %.0f%%"
                " | Brake: %.0f%%"
                " | Velocity: %.2f m/s\n",
                SAFE_BRAKING,
                actuator.getThrottlePWM(),
                actuator.getBrakePWM(),
                velocity);

            std::fflush(stdout);

            // Fault-specific simulation exit code

            std::_Exit(2);
        }

        // Normal control operation

        applyControl(actuator, request);

        velocity = updateVelocity(
            velocity,
            actuator.getAppliedAcceleration(),
            CONTROL_DT);

        std::printf(
            "[FreeRTOS ECU] CAN RX: %.1f m/s^2"
            " | Throttle: %.0f%%"
            " | Brake: %.0f%%"
            " | Velocity: %.2f m/s\n",
            request,
            actuator.getThrottlePWM(),
            actuator.getBrakePWM(),
            velocity);

        std::fflush(stdout);
    }

    std::printf("[FreeRTOS ECU] Completed\n");
    std::fflush(stdout);

    std::_Exit(EXIT_SUCCESS);
}

int main(int argc, char* argv[])
{
    // Configure expected number of control cycles

    if (argc > 2)
    {
        return EXIT_FAILURE;
    }

    if (argc == 2)
    {
        try
        {
            std::string input = argv[1];
            size_t parsed = 0;

            int count = std::stoi(input, &parsed);

            if (parsed != input.size() ||
                count <= 0 || count > 1000)
            {
                return EXIT_FAILURE;
            }

            numRequests = static_cast<size_t>(count);
        }
        catch (...)
        {
            return EXIT_FAILURE;
        }
    }

    if (!can.open("vcan0"))
    {
        std::fprintf(
            stderr,
            "[FreeRTOS ECU] Failed to open vcan0\n");

        return EXIT_FAILURE;
    }

    accelerationQueue = xQueueCreate(
        4,
        sizeof(float));

    configASSERT(accelerationQueue != nullptr);

    BaseType_t result;

    result = xTaskCreate(
        canReceiveTask,
        "CANReceive",
        configMINIMAL_STACK_SIZE,
        nullptr,
        2,
        nullptr);

    configASSERT(result == pdPASS);

    result = xTaskCreate(
        vehicleControlTask,
        "ControlTask",
        configMINIMAL_STACK_SIZE,
        nullptr,
        3,
        nullptr);

    configASSERT(result == pdPASS);

    std::printf("[FreeRTOS ECU] Ready\n");
    std::fflush(stdout);

    vTaskStartScheduler();

    return EXIT_FAILURE;
}