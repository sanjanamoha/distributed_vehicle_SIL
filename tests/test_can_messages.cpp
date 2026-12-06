#include <gtest/gtest.h>
#include <limits>

#include "can_messages.h"

using namespace CANMessages;

TEST(CANMessageTest, EncodeAcceleration)
{
    Frame frame = encodeAcceleration(2.0f);

    EXPECT_EQ(frame.id, 0x100u);
    EXPECT_EQ(frame.dlc, 2);
    EXPECT_EQ(frame.data[0], 0xC8);
    EXPECT_EQ(frame.data[1], 0x00);
}

TEST(CANMessageTest, EncodeBraking)
{
    Frame frame = encodeAcceleration(-5.0f);

    EXPECT_EQ(frame.data[0], 0x0C);
    EXPECT_EQ(frame.data[1], 0xFE);
}

TEST(CANMessageTest, DecodeAcceleration)
{
    Frame frame = encodeAcceleration(2.0f);

    float acceleration = 0.0f;

    ASSERT_TRUE(
        decodeAcceleration(frame, acceleration));

    EXPECT_FLOAT_EQ(acceleration, 2.0f);
}

TEST(CANMessageTest, DecodeBraking)
{
    Frame frame = encodeAcceleration(-2.5f);

    float acceleration = 0.0f;

    ASSERT_TRUE(
        decodeAcceleration(frame, acceleration));

    EXPECT_FLOAT_EQ(acceleration, -2.5f);
}

TEST(CANMessageTest, RejectIncorrectID)
{
    Frame frame = encodeAcceleration(2.0f);

    frame.id = 0x200;

    float acceleration = 0.0f;

    EXPECT_FALSE(
        decodeAcceleration(frame, acceleration));
}

TEST(CANMessageTest, RejectIncorrectDLC)
{
    Frame frame = encodeAcceleration(2.0f);

    frame.dlc = 1;

    float acceleration = 0.0f;

    EXPECT_FALSE(
        decodeAcceleration(frame, acceleration));
}

TEST(CANMessageTest, RejectOutOfRangePayload)
{
    Frame frame = encodeAcceleration(2.0f);

    // 300 represents +3.00 m/s^2

    frame.data[0] = 0x2C;
    frame.data[1] = 0x01;

    float acceleration = 0.0f;

    EXPECT_FALSE(
        decodeAcceleration(frame, acceleration));
}

TEST(CANMessageTest, EncodeInvalidAcceleration)
{
    Frame frame = encodeAcceleration(
        std::numeric_limits<float>::quiet_NaN());

    float acceleration = 0.0f;

    ASSERT_TRUE(
        decodeAcceleration(frame, acceleration));

    EXPECT_FLOAT_EQ(acceleration, -5.0f);
}