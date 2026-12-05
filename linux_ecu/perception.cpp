#include "radar_hal.h"
#include "perception.h"
#include <cmath>

float calculateAcceleration(float radarDistance)
{
    constexpr float SAFE_DISTANCE = 20.0f;
    constexpr float ACCELERATION = 2.0f;
    constexpr float DECELERATION = -5.0f;

    if (!std::isfinite(radarDistance) || radarDistance < 0.0f)
    {
        return DECELERATION;
    }

    if (radarDistance <= SAFE_DISTANCE)
    {
        return DECELERATION;
    }

    return ACCELERATION;
}

float processRadar(RadarHAL& radar)
{
    float distance = radar.readDistance();

    return calculateAcceleration(distance);
}
