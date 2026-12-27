/****************************************************************************************
 * File:        optimized_cpu.cpp
 * Author:      elie.ravoux
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Implementation CPU optimisee : grille/hash + OpenMP.
 ****************************************************************************************/

#include <algorithm>
#include <iostream>
#include <vector>

#include "Satellite.h"
#include "Catalogue.h"
#include "cpu.h"
#include "const.h"

using namespace std;

void updateAllSatellitesOptimizedCpu(
    vector<SatelliteState> &satelliteStates,
    double elapsedTime,
    double trigger)
{
    const long unsigned int n = satelliteStates.size();
    const uint32_t tableSize = static_cast<uint32_t>(n * RATIO_SIZE_HASH_TABLE_NB_SATELLITES);

    #pragma omp parallel for schedule(static) default(none) \
        shared(satelliteStates, elapsedTime, trigger, n, tableSize)
    for (long unsigned int i = 0; i < n; ++i)
    {
        SatelliteState &satelliteState = satelliteStates[i];
        satelliteState.updatePosition(elapsedTime);
        satelliteState.updateHash(tableSize, trigger);
    }
}

void sortAllSatellitesOptimizedCpu(vector<SatelliteState> &satelliteStates)
{
    // std::sort (GCC et MSVC/nvcc) : le tri parallele GNU n'existe pas sous nvcc.
    std::sort(satelliteStates.begin(), satelliteStates.end(), [](const SatelliteState &s1, const SatelliteState &s2)
         { return s1.hash < s2.hash; });
}

void detectCollisionsOptimizedCpu(
    vector<SatelliteState> &satelliteStates,
    const vector<int> &cellStart,
    const vector<int> &cellEnd,
    double trigger)
{
    const long unsigned int n = satelliteStates.size();
    const uint32_t tableSize = static_cast<uint32_t>(n * RATIO_SIZE_HASH_TABLE_NB_SATELLITES);

    #pragma omp parallel for schedule(dynamic, 32) default(none) \
        shared(satelliteStates, cellStart, cellEnd, trigger, n, tableSize)
    for (long unsigned int i = 0; i < n; ++i)
    {
        SatelliteState &s1 = satelliteStates[i];
        const int32_t cxS1 = s1.cx;
        const int32_t cyS1 = s1.cy;
        const int32_t czS1 = s1.cz;

        for (int32_t dx = -1; dx <= 1; ++dx)
        {
            for (int32_t dy = -1; dy <= 1; ++dy)
            {
                for (int32_t dz = -1; dz <= 1; ++dz)
                {
                    const uint32_t s2Hash = computeHash(tableSize, cxS1 + dx, cyS1 + dy, czS1 + dz);

                    const long int startIndex = cellStart[s2Hash];
                    const long int endIndex = cellEnd[s2Hash];
                    if (startIndex == -1 || endIndex == -1)
                    {
                        continue;
                    }

                    const long unsigned int jStart = (s1.hash == s2Hash) ? i + 1 : static_cast<long unsigned int>(startIndex);

                    for (long unsigned int j = jStart; j < static_cast<long unsigned int>(endIndex); ++j)
                    {
                        SatelliteState &s2 = satelliteStates[j];
                        if (s1.collidesWith(s2, trigger))
                        {
                            #pragma omp atomic write
                            s1.collided = 1;

                            #pragma omp atomic write
                            s2.collided = 1;
                        }
                    }
                }
            }
        }
    }
}

void optimizedCpu(Catalogue &c, double elapsedTime, double trigger)
{
    updateAllSatellitesOptimizedCpu(c.getSatellitesState(), elapsedTime, trigger);
    sortAllSatellitesOptimizedCpu(c.getSatellitesState());
    c.initialiseHashTable();
    detectCollisionsOptimizedCpu(c.getSatellitesState(), c.getVectorCellStart(), c.getVectorCellEnd(), trigger);
}
