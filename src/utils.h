#include <iostream>
#include <vector>

using namespace std;

// For CPU naive
void updateAllSatellitesCpuNaive(vector<SatelliteState> &satelliteStates, double elapsedTime);
void detectCollisionsCpuNaive(vector<SatelliteState> &satelliteStates, double trigger);
void naiveCpu(vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger);

//For CPU optimized
void updateAllSatellitesOptimizedCpu(vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger);
//CELLE LA DOIT METTTRE A JOUR LES SATELLITES ET COMPUTER LE HASH

void sortAllSatellites(vector<SatelliteState> &satelliteStates);
void detectCollisionsOptimizedCpu(vector<SatelliteState> &satelliteStates, double trigger);
void optimizedCpu(vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger);

 
