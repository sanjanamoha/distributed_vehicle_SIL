#include <gtest/gtest.h>
#include <limits>

#include "radar_stub.h"
#include "actuator_stub.h"
#include "perception.h"
#include "vehicle_control.h"

// Radar unit tests

TEST(RadarHALTest, DefaultDistance)
{
    RadarStub radar;

    EXPECT_FLOAT_EQ(radar.readDistance(), 50.0f);
}

TEST(RadarHALTest, InjectDistance)
{
    RadarStub radar;

    radar.setDistance(10.0f);

    EXPECT_FLOAT_EQ(radar.readDistance(), 10.0f);
}

// Actuator unit tests

TEST(ActuatorHALTest, ThrottleCommand)
{
    ActuatorStub actuator;

    actuator.writeCommand(1.0f);

    EXPECT_FLOAT_EQ(actuator.getThrottlePWM(), 50.0f);
    EXPECT_FLOAT_EQ(actuator.getBrakePWM(), 0.0f);
}

TEST(ActuatorHALTest, BrakeCommand)
{
    ActuatorStub actuator;

    actuator.writeCommand(-2.5f);

    EXPECT_FLOAT_EQ(actuator.getThrottlePWM(), 0.0f);
    EXPECT_FLOAT_EQ(actuator.getBrakePWM(), 50.0f);
}

TEST(ActuatorHALTest, OutputSaturation)
{
    ActuatorStub actuator;

    actuator.writeCommand(4.0f);

    EXPECT_FLOAT_EQ(actuator.getThrottlePWM(), 100.0f);
    EXPECT_FLOAT_EQ(actuator.getAppliedAcceleration(), 2.0f);
}

TEST(ActuatorHALTest, SwitchFromThrottleToBrake)
{
    ActuatorStub actuator;

    actuator.writeCommand(2.0f);
    actuator.writeCommand(-5.0f);

    EXPECT_FLOAT_EQ(actuator.getThrottlePWM(), 0.0f);
    EXPECT_FLOAT_EQ(actuator.getBrakePWM(), 100.0f);
}

TEST(ActuatorHALTest, InvalidCommand)
{
    ActuatorStub actuator;

    actuator.writeCommand(
        std::numeric_limits<float>::quiet_NaN());

    EXPECT_FLOAT_EQ(actuator.getThrottlePWM(), 0.0f);
    EXPECT_FLOAT_EQ(actuator.getBrakePWM(), 100.0f);
}

// Peripheral integration tests

TEST(HALIntegrationTest, ClearRoad)
{
    RadarStub radar(50.0f);
    ActuatorStub actuator;

    float request = processRadar(radar);

    applyControl(actuator, request);

    EXPECT_FLOAT_EQ(actuator.getThrottlePWM(), 100.0f);
    EXPECT_FLOAT_EQ(actuator.getBrakePWM(), 0.0f);
}

TEST(HALIntegrationTest, ObstacleDetected)
{
    RadarStub radar(10.0f);
    ActuatorStub actuator;

    float request = processRadar(radar);

    applyControl(actuator, request);

    EXPECT_FLOAT_EQ(actuator.getThrottlePWM(), 0.0f);
    EXPECT_FLOAT_EQ(actuator.getBrakePWM(), 100.0f);
}

TEST(HALIntegrationTest, RadarFailure)
{
    RadarStub radar(-1.0f);
    ActuatorStub actuator;

    float request = processRadar(radar);

    applyControl(actuator, request);

    EXPECT_FLOAT_EQ(actuator.getBrakePWM(), 100.0f);
}

TEST(HALIntegrationTest, VehicleBrakingResponse)
{
    RadarStub radar(10.0f);
    ActuatorStub actuator;

    float request = processRadar(radar);

    applyControl(actuator, request);

    float velocity = updateVelocity(
        10.0f,
        actuator.getAppliedAcceleration(),
        1.0f);

    EXPECT_FLOAT_EQ(velocity, 5.0f);
}