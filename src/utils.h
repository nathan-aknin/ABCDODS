#include <iostream>
#include <vector>

using namespace std;

// For CPU naive
void updateAllSatellitesCpuNaive(vector<SatelliteState> &satelliteStates, double elapsedTime);
void detectCollisionsCpuNaive(vector<SatelliteState> &satelliteStates, double trigger);
void naiveCpu(vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger);
