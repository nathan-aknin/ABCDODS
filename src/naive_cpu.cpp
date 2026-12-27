/****************************************************************************************
 * File:        naive_cpu.cpp
 * Author:      elie.ravoux
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Implementation CPU naive (O(n^2)) servant de reference.
 ****************************************************************************************/

#include <iostream>
#include <vector>
#include "Satellite.h"
#include "cpu.h"

using namespace std;

void updateAllSatellitesCpuNaive(vector<SatelliteState> &satelliteStates, double elapsedTime)
{
    for (SatelliteState &satelliteState : satelliteStates)
    {
        satelliteState.updatePosition(elapsedTime);
    }
}

void detectCollisionsCpuNaive(vector<SatelliteState> &satelliteStates, double trigger)
{
    for (long unsigned int i = 0; i < satelliteStates.size(); ++i)
    {
        for (long unsigned int j = i + 1; j < satelliteStates.size(); ++j)
        {
            if (satelliteStates[i].collidesWith(satelliteStates[j], trigger))
            {
                satelliteStates[i].collided = 1;
                satelliteStates[j].collided = 1;
            }
        }
    }
}

void naiveCpu(vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger)
{
    updateAllSatellitesCpuNaive(satelliteStates, elapsedTime);
    detectCollisionsCpuNaive(satelliteStates, trigger);
}