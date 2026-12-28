/****************************************************************************************
 * File:        gpu_context.cuh
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Buffers GPU persistants (H2D/D2H) du broad-phase global.
 ****************************************************************************************/

#ifndef GPU_CONTEXT_CUH
#define GPU_CONTEXT_CUH

#include "broadphase.h"
#include "const.h"

#if defined(__CUDACC__)
#include <cuda_runtime.h>
#endif

// Buffers GPU du broad-phase global. Les champs existent aussi cote host
// (build g++) pour que main.cpp compile sans CUDA ; les methodes CUDA non.
struct GpuContext
{
    SatelliteState *d_states = nullptr;
    uint32_t *counts = nullptr;
    uint32_t *offsets = nullptr;
    uint32_t *cursor = nullptr;
    uint32_t *sorted = nullptr;
    uint32_t *blockSums = nullptr;

#if defined(__CUDACC__)
    void alloc(BroadPhaseParams params)
    {
        cudaMalloc(&d_states, params.n * sizeof(SatelliteState));
        cudaMalloc(&counts, params.tableSize * sizeof(uint32_t));
        cudaMalloc(&offsets, (params.tableSize + 1) * sizeof(uint32_t));
        cudaMalloc(&cursor, params.tableSize * sizeof(uint32_t));
        cudaMalloc(&sorted, params.n * sizeof(uint32_t));
        cudaMalloc(&blockSums, (params.tableSize + BLOCK_SIZE - 1) / BLOCK_SIZE * sizeof(uint32_t));
    }

    void init(std::vector<SatelliteState> &states, BroadPhaseParams params)
    {
        cudaMemcpy(d_states, states.data(), params.n * sizeof(SatelliteState),
                   cudaMemcpyHostToDevice);
        cudaMemset(counts, 0, params.tableSize * sizeof(uint32_t));
    }

    void D2H(std::vector<SatelliteState> &states, BroadPhaseParams params)
    {
        cudaMemcpy(states.data(), d_states, params.n * sizeof(SatelliteState),
                   cudaMemcpyDeviceToHost);
    }

    // Remet les pointeurs a nullptr pour qu'un second appel (destructeur) soit sans effet.
    void freeAll()
    {
        cudaFree(d_states);
        cudaFree(counts);
        cudaFree(offsets);
        cudaFree(cursor);
        cudaFree(sorted);
        cudaFree(blockSums);
        d_states = nullptr;
        counts = nullptr;
        offsets = nullptr;
        cursor = nullptr;
        sorted = nullptr;
        blockSums = nullptr;
    }

    ~GpuContext() { freeAll(); }
#endif
};

#endif // GPU_CONTEXT_CUH
