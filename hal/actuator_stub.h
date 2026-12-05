#ifndef ACTUATOR_STUB_H
#define ACTUATOR_STUB_H

#include "actuator_hal.h"

class ActuatorStub : public ActuatorHAL
{
private:
    float throttlePWM = 0.0f;
    float brakePWM = 0.0f;

public:
    void writeCommand(float acceleration) override;

    float getThrottlePWM() const;
    float getBrakePWM() const;

    float getAppliedAcceleration() const;
};

#endif
