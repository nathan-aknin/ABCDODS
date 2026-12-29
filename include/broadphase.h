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

// error checking macro
#define cudaCheckErrors(msg)                                   \
    do                                                         \
    {                                                          \
        cudaError_t __err = cudaGetLastError();                \
        if (__err != cudaSuccess)                              \
        {                                                      \
            fprintf(stderr, "Fatal error: %s (%s at %s:%d)\n", \
                    msg, cudaGetErrorString(__err),            \
                    __FILE__, __LINE__);                       \
            fprintf(stderr, "*** FAILED - ABORTING\n");        \
            exit(1);                                           \
        }                                                      \
    } while (0)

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
__global__ void computeBuckets(SatelliteState *states, BroadPhaseParams p);
__global__ void countBuckets(const SatelliteState *states, uint32_t *counts, BroadPhaseParams p);
__global__ void scanBlocks(const uint32_t *counts, uint32_t *blockSums, BroadPhaseParams p);
__global__ void scanBlockSum(uint32_t *blockSums, BroadPhaseParams p);
__global__ void addBlockPrefix(const uint32_t *counts, const uint32_t *blockSums,
                               uint32_t *offsets, uint32_t *cursor, BroadPhaseParams p);
__global__ void scatterIndices(const SatelliteState *states, uint32_t *cursor,
                               uint32_t *sorted, BroadPhaseParams p);
#endif

// --- broadphase_global.cu : variante grille/hash en memoire globale ---
double broadphaseGlobal(GpuContext &ctx, std::vector<SatelliteState> &states, BroadPhaseParams params, double elapsedTime);
double broadphaseShared(GpuContext &ctx, std::vector<SatelliteState> &states, BroadPhaseParams params, double elapsedTime);

#if defined(__CUDACC__)
// --- hash_diag.cu : diagnostic de la distribution des buckets ---
void diagnoseHash(const std::vector<SatelliteState> &states, double trigger);
#endif

#endif
