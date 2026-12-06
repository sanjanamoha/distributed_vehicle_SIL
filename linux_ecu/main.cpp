#include <iostream>
#include <thread>
#include <chrono>

#include "perception.h"
#include "radar_stub.h"
#include "virtual_can.h"
#include "can_messages.h"

int main()
{
    RadarStub radar;
    VirtualCAN can;

    if (!can.open("vcan0"))
    {
        std::cerr
            << "[Linux ECU] Failed to open vcan0\n";

        return 1;
    }

    const float radarDistances[] = {
        50.0f,
        40.0f,
        30.0f,
        20.0f,
        10.0f,
        5.0f,
        50.0f
    };

    std::cout
        << "[Linux ECU] Started"
        << std::endl;

    for (float distance : radarDistances)
    {
        radar.setDistance(distance);

        float request = processRadar(radar);

        CANMessages::Frame frame =
            CANMessages::encodeAcceleration(request);

        if (!can.send(frame))
        {
            std::cerr
                << "[Linux ECU] CAN transmission failed\n";

            return 1;
        }

        std::cout
            << "[Linux ECU] Radar: "
            << distance
            << " m | CAN TX: "
            << request
            << " m/s^2"
            << std::endl;

        std::this_thread::sleep_for(
            std::chrono::milliseconds(100));
    }

    std::cout
        << "[Linux ECU] Completed"
        << std::endl;

    return 0;
}