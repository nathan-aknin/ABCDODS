/****************************************************************************************
 * File:        cpu.h
 * Author:      elie.ravoux
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Declarations des variantes CPU (naive et optimisee).
 ****************************************************************************************/

#ifndef CPU_H
#define CPU_H

#include <vector>

#include "Catalogue.h"
#include "Satellite.h"

// For CPU naive
void updateAllSatellitesCpuNaive(std::vector<SatelliteState> &satelliteStates, double elapsedTime);
void detectCollisionsCpuNaive(std::vector<SatelliteState> &satelliteStates, double trigger);
void naiveCpu(std::vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger);

// For CPU optimized
void updateAllSatellitesOptimizedCpu(std::vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger);
void sortAllSatellitesOptimizedCpu(std::vector<SatelliteState> &satelliteStates);
void detectCollisionsOptimizedCpu(std::vector<SatelliteState> &satelliteStates, const std::vector<int> &cellStart, const std::vector<int> &cellEnd, double trigger);
void optimizedCpu(Catalogue &c, double elapsedTime, double trigger);

#endif
