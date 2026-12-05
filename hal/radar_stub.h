#ifndef RADAR_STUB_H
#define RADAR_STUB_H

#include "radar_hal.h"

class RadarStub : public RadarHAL
{
private:
    float distance;

public:
    explicit RadarStub(float initialDistance = 50.0f);

    float readDistance() override;

    void setDistance(float newDistance);
};

#endif
