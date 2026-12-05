#include <gtest/gtest.h>
#include "vehicle_control.h"

TEST(VehicleControlTest, Acceleration)
{
    EXPECT_FLOAT_EQ(
        updateVelocity(10.0f, 2.0f, 1.0f), 12.0f);
}

TEST(VehicleControlTest, Braking)
{
    EXPECT_FLOAT_EQ(
        updateVelocity(10.0f, -5.0f, 1.0f), 5.0f);
}

TEST(VehicleControlTest, CompleteStop)
{
    EXPECT_FLOAT_EQ(
        updateVelocity(5.0f, -5.0f, 1.0f), 0.0f);
}

TEST(VehicleControlTest, PreventNegativeVelocity)
{
    EXPECT_FLOAT_EQ(
        updateVelocity(2.0f, -5.0f, 1.0f), 0.0f);
}

TEST(VehicleControlTest, ConstantVelocity)
{
    EXPECT_FLOAT_EQ(
        updateVelocity(10.0f, 0.0f, 1.0f), 10.0f);
}

TEST(VehicleControlTest, ControlCycle100ms)
{
    EXPECT_FLOAT_EQ(
        updateVelocity(10.0f, 2.0f, 0.1f), 10.2f);
}
