#include <cstdio>
#include <cstdlib>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "vehicle_control.h"
#include "actuator_stub.h"

static QueueHandle_t accelerationQueue = nullptr;

static ActuatorStub actuator;

static constexpr float CONTROL_DT = 0.1f;

static constexpr float accelerationRequests[] = {
    2.0f,
    2.0f,
    2.0f,
    -5.0f,
    -5.0f,
    -5.0f,
    2.0f
};

static constexpr size_t NUM_REQUESTS =
    sizeof(accelerationRequests) /
    sizeof(accelerationRequests[0]);

// Task 1: Simulated acceleration input

void inputTask(void* parameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    for (float request : accelerationRequests)
    {
        BaseType_t result = xQueueSend(
            accelerationQueue,
            &request,
            pdMS_TO_TICKS(100));

        configASSERT(result == pdPASS);

        vTaskDelayUntil(
            &lastWakeTime,
            pdMS_TO_TICKS(100));
    }

    vTaskSuspend(nullptr);
}

// Task 2: Vehicle control and actuator output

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

        // Apply request through hardware abstraction

        applyControl(actuator, request);

        // Update simulated vehicle velocity

        velocity = updateVelocity(
            velocity,
            actuator.getAppliedAcceleration(),
            CONTROL_DT);

        std::printf(
            "[FreeRTOS ECU] Request: %.1f m/s^2"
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

    // Terminate the host simulation after the test sequence.
    // This is not part of production RTOS task behavior.

    std::_Exit(EXIT_SUCCESS);
}

int main()
{
    std::printf("[FreeRTOS ECU] Started\n");
    std::fflush(stdout);

    accelerationQueue = xQueueCreate(
        4,
        sizeof(float));

    configASSERT(accelerationQueue != nullptr);

    BaseType_t result;

    result = xTaskCreate(
        inputTask,
        "InputTask",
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

    vTaskStartScheduler();

    // Reaching here indicates scheduler startup failure.

    return EXIT_FAILURE;
}