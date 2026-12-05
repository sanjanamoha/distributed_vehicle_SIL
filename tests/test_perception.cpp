#include <gtest/gtest.h>
#include <limits>
#include "perception.h"

TEST(PerceptionTest, ClearRoad)
{
    EXPECT_FLOAT_EQ(calculateAcceleration(50.0f), 2.0f);
}

TEST(PerceptionTest, ObstacleDetected)
{
    EXPECT_FLOAT_EQ(calculateAcceleration(10.0f), -5.0f);
}

TEST(PerceptionTest, BoundaryDistance)
{
    EXPECT_FLOAT_EQ(calculateAcceleration(20.0f), -5.0f);
}

TEST(PerceptionTest, JustAboveBoundary)
{
    EXPECT_FLOAT_EQ(calculateAcceleration(20.1f), 2.0f);
}

TEST(PerceptionTest, InvalidRadarDistance)
{
    EXPECT_FLOAT_EQ(calculateAcceleration(-1.0f), -5.0f);
}

TEST(PerceptionTest, InvalidRadarData)
{
    float invalidData = std::numeric_limits<float>::quiet_NaN();

    EXPECT_FLOAT_EQ(calculateAcceleration(invalidData), -5.0f);
}
