#ifndef RADAR_HAL_H
#define RADAR_HAL_H

class RadarHAL
{
public:
    virtual ~RadarHAL() = default;

    virtual float readDistance() = 0;
};

#endif
