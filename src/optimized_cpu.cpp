#include <iostream>
#include <vector>
#include <algorithm>

#include "Satellite.h"
#include "Catalogue.h"
#include "utils.h"
#include "const.h"

using namespace std;

void updateAllSatellitesOptimizedCpu(vector<SatelliteState> &satelliteStates, double elapsedTime, double trigger)
{
    for (SatelliteState satelliteState : satelliteStates)
    {
        satelliteState.updatePosition(elapsedTime);
        satelliteState.updateHash(satelliteStates.size() * RATIO_SIZE_HASH_TABLE_NB_SATELLITES, trigger);
    }
}

void sortAllSatellitesOptimizedCpu(vector<SatelliteState> &satelliteStates)
{
    sort(satelliteStates.begin(), satelliteStates.end(), [](const SatelliteState &s1, const SatelliteState &s2)
         { return s1.hash < s2.hash; });
}

void detectCollisionsOptimizedCpu(vector<SatelliteState> &satelliteStates,const vector<int> &cellStart,const vector<int> &cellEnd, double trigger)
{
    for (long unsigned int i = 0; i < satelliteStates.size(); ++i)
    {
        SatelliteState &s1 = satelliteStates[i];
        int32_t cxS1 = s1.cx;
        int32_t cyS1 = s1.cy;
        int32_t czS1 = s1.cz;

        for (int32_t cxS2 = cxS1 - 1; cxS2 <= cxS1 + 1; ++cxS2)
        {
            for (int32_t cyS2 = cyS1 - 1; cyS2 <= cyS1 + 1; ++cyS2)
            {
                for (int32_t czS2 = czS1 - 1; czS2 <= czS1 + 1; ++czS2)
                {
                    uint32_t s2Hash = computeHash(satelliteStates.size() * RATIO_SIZE_HASH_TABLE_NB_SATELLITES, cxS2, cyS2, czS2);
                    int startIndex = cellStart[s2Hash];
                    int endIndex = cellEnd[s2Hash];

                    if (s1.hash == s2Hash)
                    {
                        startIndex = i + 1;
                    }

                    if (startIndex != -1 && endIndex != -1)
                    {
                        for (int j = startIndex; j < endIndex; ++j)
                        {
                            if (s1.collidesWith(satelliteStates[j], trigger))
                            {
                                s1.collided = 1;
                                satelliteStates[j].collided = 1;
                            }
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
    detectCollisionsOptimizedCpu(c.getSatellitesState(),c.getVectorCellStart(), c.getVectorCellEnd(), trigger);
}