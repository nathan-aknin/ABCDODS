/****************************************************************************************
 * File:        broadphase.h
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Parametres de la broad-phase et declarations des variantes GPU.
 ****************************************************************************************/

#ifndef BROADPHASE_H
#define BROADPHASE_H

#include <cstdint>
#include <vector>

#include "Satellite.h"

struct BroadPhaseParams
{
    int n;              // nombre d'objets
    double trigger;     // seuil de collision (km) = cote de cellule
    uint32_t tableSize; // nombre de buckets = 2 * n
    uint32_t numBlocks;
};

struct GpuContext; // defini dans gpu_context.cuh (CUDA seulement)

// --- propagate.cu : kernel de propagation, partage par les 2 variantes GPU ---
#if defined(__CUDACC__)
__global__ void propagateStates(SatelliteState *states, int n, double elapsedTime);
#endif

// --- broadphase_global.cu : variante grille/hash en memoire globale ---
double broadphaseGlobal(GpuContext &ctx, std::vector<SatelliteState> &states, BroadPhaseParams params, double elapsedTime);
double broadphaseGlobalOpt(GpuContext &ctx, std::vector<SatelliteState> &states, BroadPhaseParams params, double elapsedTime);

#endif
