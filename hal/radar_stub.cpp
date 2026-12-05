#include "radar_stub.h"

RadarStub::RadarStub(float initialDistance)
    : distance(initialDistance)
{
}

float RadarStub::readDistance()
{
    return distance;
}

void RadarStub::setDistance(float newDistance)
{
    distance = newDistance;
}
