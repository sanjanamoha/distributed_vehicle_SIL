#ifndef CAN_MESSAGES_H
#define CAN_MESSAGES_H

#include <cstdint>
#include <cmath>
#include <algorithm>

namespace CANMessages
{
    constexpr uint32_t ACCEL_REQUEST_ID = 0x100;

    constexpr uint8_t ACCEL_REQUEST_DLC = 2;

    struct Frame
    {
        uint32_t id = 0;
        uint8_t dlc = 0;
        uint8_t data[8] = {};
    };

    inline Frame encodeAcceleration(float acceleration)
    {
        if (!std::isfinite(acceleration))
        {
            acceleration = -5.0f;
        }

        acceleration = std::clamp(
            acceleration, -5.0f, 2.0f);

        int16_t raw = static_cast<int16_t>(
            std::lround(acceleration * 100.0f));

        uint16_t bits = static_cast<uint16_t>(raw);

        Frame frame{};

        frame.id = ACCEL_REQUEST_ID;
        frame.dlc = ACCEL_REQUEST_DLC;

        frame.data[0] =
            static_cast<uint8_t>(bits & 0xFF);

        frame.data[1] =
            static_cast<uint8_t>((bits >> 8) & 0xFF);

        return frame;
    }

    inline bool decodeAcceleration(
        const Frame& frame,
        float& acceleration)
    {
        if (frame.id != ACCEL_REQUEST_ID ||
            frame.dlc != ACCEL_REQUEST_DLC)
        {
            return false;
        }

        uint16_t bits =
            static_cast<uint16_t>(frame.data[0]) |
            (static_cast<uint16_t>(frame.data[1]) << 8);

        int32_t raw = bits;

        if (bits >= 0x8000)
        {
            raw -= 65536;
        }

        if (raw < -500 || raw > 200)
        {
            return false;
        }

        acceleration =
            static_cast<float>(raw) / 100.0f;

        return true;
    }
}

#endif