#include <cstdio>
#include <cstdlib>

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

static constexpr size_t NUM_REQUESTS = 7;

// Task 1: Receive acceleration requests over CAN

void canReceiveTask(void* parameters)
{
    CANMessages::Frame frame{};
    float acceleration = 0.0f;

    TickType_t lastMessageTime =
        xTaskGetTickCount();

    size_t receivedCount = 0;

    while (receivedCount < NUM_REQUESTS)
    {
        if (can.receive(frame) &&
            CANMessages::decodeAcceleration(
                frame, acceleration))
        {
            BaseType_t result = xQueueSend(
                accelerationQueue,
                &acceleration,
                pdMS_TO_TICKS(100));

            configASSERT(result == pdPASS);

            lastMessageTime =
                xTaskGetTickCount();

            ++receivedCount;
        }
        else
        {
            TickType_t elapsed =
                xTaskGetTickCount() - lastMessageTime;

            if (elapsed >= pdMS_TO_TICKS(5000))
            {
                std::fprintf(
                    stderr,
                    "[FreeRTOS ECU] CAN timeout\n");

                std::_Exit(EXIT_FAILURE);
            }

            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }

    vTaskSuspend(nullptr);
}

// Task 2: Vehicle control

void vehicleControlTask(void* parameters)
{
    float velocity = 0.0f;
    float request = 0.0f;

    for (size_t i = 0; i < NUM_REQUESTS; ++i)
    {
        BaseType_t result = xQueueReceive(
            accelerationQueue,
            &request,
            portMAX_DELAY);

        configASSERT(result == pdPASS);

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

int main()
{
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