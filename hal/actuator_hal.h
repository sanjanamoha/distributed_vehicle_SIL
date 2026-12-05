#ifndef ACTUATOR_HAL_H
#define ACTUATOR_HAL_H

class ActuatorHAL
{
public:
    virtual ~ActuatorHAL() = default;

    virtual void writeCommand(float acceleration) = 0;
};

#endif
