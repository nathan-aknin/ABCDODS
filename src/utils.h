#ifndef UTILS_H
#define UTILS_H

#include <iostream>
#include <vector>

#include "Catalogue.h"
#include "Satellite.h"

using namespace std;

// For CPU naive
void updateAllSatellitesCpuNaive(vector<SatelliteState> &satelliteStates, double elapsedTime);
void detectCollisionsCpuNaive(vector<SatelliteState> &satelliteStates, double trigger);
void naiveCpu(vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger);

//For CPU optimized
void updateAllSatellitesOptimizedCpu(vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger);
//CELLE LA DOIT METTTRE A JOUR LES SATELLITES ET COMPUTER LE HASH

void sortAllSatellitesOptimizedCpu(vector<SatelliteState> &satelliteStates);
void detectCollisionsOptimizedCpu(vector<SatelliteState> &satelliteStates,const vector<uint32_t> &cellStart,const vector<uint32_t> &cellEnd, double trigger);
void optimizedCpu(Catalogue &c, double elapsedTime, double trigger);

#endif
