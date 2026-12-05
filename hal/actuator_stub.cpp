#include "actuator_stub.h"
#include <algorithm>
#include <cmath>

void ActuatorStub::writeCommand(float acceleration)
{
    constexpr float MAX_ACCEL = 2.0f;
    constexpr float MAX_BRAKE = 5.0f;

    throttlePWM = 0.0f;
    brakePWM = 0.0f;

    if (!std::isfinite(acceleration))
    {
        brakePWM = 100.0f;
        return;
    }

    if (acceleration > 0.0f)
    {
        throttlePWM = std::clamp(
            acceleration / MAX_ACCEL * 100.0f,
            0.0f, 100.0f);
    }
    else if (acceleration < 0.0f)
    {
        brakePWM = std::clamp(
            -acceleration / MAX_BRAKE * 100.0f,
            0.0f, 100.0f);
    }
}

float ActuatorStub::getThrottlePWM() const
{
    return throttlePWM;
}

float ActuatorStub::getBrakePWM() const
{
    return brakePWM;
}

float ActuatorStub::getAppliedAcceleration() const
{
    return (throttlePWM / 100.0f) * 2.0f
         - (brakePWM / 100.0f) * 5.0f;
}
