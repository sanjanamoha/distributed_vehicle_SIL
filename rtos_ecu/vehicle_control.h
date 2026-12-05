#ifndef VEHICLE_CONTROL_H
#define VEHICLE_CONTROL_H

class ActuatorHAL;

float updateVelocity(float velocity,
                     float acceleration,
                     float deltaTime);

void applyControl(ActuatorHAL& actuator,
                  float accelerationRequest);

#endif