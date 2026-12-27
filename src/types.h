#ifndef TYPES_H
#define TYPES_H

#include <cstdint>
#include <vector>

#include "Satellite.h"

struct BroadPhaseParams
{
    int n;              // nombre d'objets
    double trigger;     // seuil de collision (km) = cote de cellule
    uint32_t tableSize; // nombre de buckets = 2 * n
};

// --- propagate.cu : kernel de propagation, partage par les 2 variantes GPU ---
#if defined(__CUDACC__)
__global__ void propagateStates(SatelliteState *states, int n, double elapsedTime);
#endif

// --- broadphase_global.cu : variante grille/hash en memoire globale ---
void broadphaseGlobal(std::vector<SatelliteState> &states, BroadPhaseParams params, double elapsedTime);

#endif // TYPES_H
