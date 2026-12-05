#include "actuator_hal.h"
#include "vehicle_control.h"

float updateVelocity(float velocity,
                     float acceleration,
                     float deltaTime)
{
    float newVelocity = velocity + acceleration * deltaTime;

    if (newVelocity < 0.0f)
    {
        newVelocity = 0.0f;
    }

    return newVelocity;
}

void applyControl(ActuatorHAL& actuator,
                  float accelerationRequest)
{
    actuator.writeCommand(accelerationRequest);
}

