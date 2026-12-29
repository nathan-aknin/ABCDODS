/*************************************************************************
 * File:        propagate.cu
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    CUDA propagation kernel, SHARED by 2 variants of broadphase
 *    computation
 *************************************************************************/

#include <cuda_runtime.h>

#include "broadphase.h"
#include "const.h"

// Avance la position de chaque objet d'un pas de temps (drift lineaire).
// 1 thread par objet ; sortie immediate si idx >= n.
__global__ void propagateStates(SatelliteState *states, int n, double elapsedTime)
{
    int idx = threadIdx.x + blockDim.x * blockIdx.x;
    if (idx < n)
        states[idx].updatePosition(elapsedTime);
}

// Calcule cellule et hash de chaque objet, et les stocke DANS states[i].
__global__ void computeBuckets(SatelliteState *states, BroadPhaseParams p)
{
    int idx = threadIdx.x + blockDim.x * blockIdx.x;
    if (idx < p.n)
    {
        states[idx].updateHash(p.tableSize, p.trigger);
        states[idx].collided = 0;
    }
}

// Compte les objets par bucket.
__global__ void countBuckets(const SatelliteState *states, uint32_t *counts, BroadPhaseParams p)
{
    int idx = threadIdx.x + blockDim.x * blockIdx.x;
    if (idx < p.n)
    {
        uint32_t h = states[idx].hash;
        atomicAdd(&counts[h], 1u);
    }
}

// scan des tranches en parallele de chaque bloc
__global__ void scanBlocks(const uint32_t *counts, uint32_t *blockSums, BroadPhaseParams p)
{
    __shared__ uint32_t tiles[BLOCK_SIZE];
    int tx = threadIdx.x;
    int start = blockDim.x * blockIdx.x;

    tiles[tx] = (start + tx < p.tableSize) ? counts[start + tx] : 0;
    __syncthreads();

    for (int d = 1; d < blockDim.x; d *= 2)
    {
        uint32_t add = (tx >= d) ? tiles[tx - d] : 0u;
        __syncthreads();
        if (tx >= d)
            tiles[tx] += add;
        __syncthreads();
    }

    if (tx == blockDim.x - 1)
        blockSums[blockIdx.x] = tiles[tx];
}

// scan exclusif qui donne l'offset de départ de chaque bloc
__global__ void scanBlockSum(uint32_t *blockSums, BroadPhaseParams p)
{
    __shared__ uint32_t tiles[BLOCK_SIZE];
    const int tx = threadIdx.x;
    uint32_t carry = 0u;

    for (uint32_t base = 0u; base < p.numBlocks; base += BLOCK_SIZE)
    {
        const uint32_t b = base + tx;
        const uint32_t val = (b < p.numBlocks) ? blockSums[b] : 0u;

        tiles[tx] = val;
        __syncthreads();

        for (int d = 1; d < blockDim.x; d *= 2)
        {
            uint32_t add = (tx >= d) ? tiles[tx - d] : 0u;
            __syncthreads();
            if (tx >= d)
                tiles[tx] += add;
            __syncthreads();
        }

        if (b < p.numBlocks)
            blockSums[b] = carry + tiles[tx] - val;

        carry += tiles[blockDim.x - 1];
        __syncthreads();
    }
}

// ajout des offsets sommés par bloc a chaque élément de ce bloc
__global__ void addBlockPrefix(const uint32_t *counts, const uint32_t *blockSums,
                               uint32_t *offsets, uint32_t *cursor, BroadPhaseParams p)
{
    __shared__ uint32_t tiles[BLOCK_SIZE];
    int tx = threadIdx.x;
    int idx = blockIdx.x * blockDim.x + tx;

    const uint32_t val = (idx < p.tableSize) ? counts[idx] : 0u;
    tiles[tx] = val;
    __syncthreads();

    for (int d = 1; d < blockDim.x; d *= 2)
    {
        uint32_t add = (tx >= d) ? tiles[tx - d] : 0u;
        __syncthreads();
        if (tx >= d)
            tiles[tx] += add;
        __syncthreads();
    }

    if (idx < p.tableSize)
    {
        const uint32_t prefix = blockSums[blockIdx.x] + tiles[tx] - val;
        offsets[idx] = prefix;
        cursor[idx] = prefix;
        if (idx == p.tableSize - 1)
            offsets[p.tableSize] = prefix + val;
    }
}

// 1 thread par objet : pos = atomicAdd(&cursor[states[i].hash], 1) ; sorted[pos] = i
// Range les indices d'objets en listes contiguës par bucket dans sorted.
__global__ void scatterIndices(const SatelliteState *states, uint32_t *cursor,
                               uint32_t *sorted, BroadPhaseParams p)
{
    int idx = threadIdx.x + blockDim.x * blockIdx.x;
    if (idx < p.n)
    {
        uint32_t h = states[idx].hash;
        uint32_t pos = atomicAdd(&cursor[h], 1);
        sorted[pos] = static_cast<uint32_t>(idx);
    }
}
