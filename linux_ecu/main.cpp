#include <iostream>
#include <thread>
#include <chrono>

#include "perception.h"
#include "radar_stub.h"

int main()
{
    RadarStub radar;

    const float radarDistances[] = {
        50.0f,
        40.0f,
        30.0f,
        20.0f,
        10.0f,
        5.0f,
        50.0f
    };

    std::cout << "[Linux ECU] Started\n";

    for (float distance : radarDistances)
    {
        radar.setDistance(distance);

        float request = processRadar(radar);

        std::cout
            << "[Linux ECU] Radar: "
            << radar.readDistance()
            << " m | Acceleration request: "
            << request
            << " m/s^2"
            << std::endl;

        std::this_thread::sleep_for(
            std::chrono::milliseconds(100));
    }

    std::cout << "[Linux ECU] Completed\n";

    return 0;
}