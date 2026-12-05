#ifndef PERCEPTION_H
#define PERCEPTION_H

class RadarHAL;

float calculateAcceleration(float radarDistance);

float processRadar(RadarHAL& radar);

#endif
