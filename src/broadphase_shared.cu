/****************************************************************************************
 * File:        broadphase_shared.cu
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Broad-phase via grille/hash tuilee en memoire partagee (shared memory).
 ****************************************************************************************/

#include <cuda_runtime.h>

#include "broadphase.h"
#include "gpu_context.cuh"
#include "benchmark.h"
#include "const.h"

// Broad-phase : teste chaque objet contre les objets des buckets voisins et
// marque les deux objets en collision (drapeau dans states, pas de liste).
/* __global__ void findPairsShared(SatelliteState *states, const uint32_t *offsets,
                                const uint32_t *sorted, BroadPhaseParams p)
{
    __shared__ double sx[TILE], sy[TILE], sz[TILE];
    __shared__ uint32_t sj[TILE];
    __shared__ uint32_t neigh[27];
    __shared__ int nNeigh;

    const int bucket = blockIdx.x;
    const int tx = threadIdx.x;
    const uint32_t iStart = offsets[bucket];
    const uint32_t iEnd = offsets[bucket + 1];
    if (iStart == iEnd)
        return;

    // thread 0 calcule ses 27 hashes voisins
    if (tx == 0)
    {
        const SatelliteState &first = states[sorted[iStart]];
        int count = 0;
        for (int32_t dx = -1; dx <= 1; ++dx)
        {
            for (int32_t dy = -1; dy <= 1; ++dy)
            {
                for (int32_t dz = -1; dz <= 1; ++dz)
                {
                    const uint32_t h = computeHash(p.tableSize, first.cx + dx, first.cy + dy, first.cz + dz);
                    bool dup = false;
                    for (int n = 0; n < count; n++)
                        if (neigh[n] == h) { dup = true; break; }
                    if (!dup)
                        neigh[count++] = h;
                }
            }
        }
        nNeigh = count;
    }
    __syncthreads();

    for (uint32_t base = offsets[neigh[p.n]]; base < offsets[neigh[p.n] + 1]; base += TILE)
    {
        int k = tx;
        if ((base + k) < p.tableSize)
        {
            uint32_t j = sorted[base + k];
            sj[k] = j;
            sx[k] = states[j].x;
            sy[k] = states[j].y;
            sz[k] = states[j].z;
        }
        else
            sj[k] = UINT32_MAX;

        __syncthreads();

        for (uint32_t idx = iStart + tx; idx < iEnd; idx += BLOCK_SIZE)
        {
            uint32_t i = sorted[idx];
            const uint32_t xi = states[i].x;
            const uint32_t yi = states[i].y;
            const uint32_t zi = states[i].z;
            bool hit = false;

            for (uint32_t k = iStart; k < iEnd; ++k)
            {
                uint32_t j = sj[k];
                if (j <= i)
                    continue;

                if (states[i].collidesWith(states[j], p.trigger))
                {
                    states[j].collided = 1;
                    hit = true;
                }
                if (hit)
                    states[i].collided = 1;
            }
            __syncthreads();
        }
    }
}
 */

__global__ void findPairsShared(SatelliteState *states, const uint32_t *offsets,
                                const uint32_t *sorted, BroadPhaseParams p)
{
    __shared__ double sx[TILE], sy[TILE], sz[TILE];
    __shared__ uint32_t sj[TILE];
    __shared__ uint32_t neigh[27];
    __shared__ int nNeigh;

    const int tx = threadIdx.x;
    const int bucket = blockIdx.x;
    const uint32_t iStart = offsets[bucket];
    const uint32_t iEnd = offsets[bucket + 1];
    if (iStart == iEnd)
        return; // condition uniforme dans le bloc

    // shortcut: suppose qu'un bucket contient une seule cellule (collisions de hash rares).
    // Si faux negatifs, passer a l'union des voisinages ou trier par cellule.
    if (tx == 0)
    {
        const SatelliteState &first = states[sorted[iStart]];
        int count = 0;
        for (int32_t dx = -1; dx <= 1; ++dx)
        {
            for (int32_t dy = -1; dy <= 1; ++dy)
            {
                for (int32_t dz = -1; dz <= 1; ++dz)
                {
                    const uint32_t h = computeHash(p.tableSize, first.cx + dx,
                                                   first.cy + dy, first.cz + dz);
                    bool dup = false;
                    for (int n = 0; n < count; ++n)
                        if (neigh[n] == h)
                        {
                            dup = true;
                            break;
                        }
                    if (!dup)
                        neigh[count++] = h;
                }
            }
        }
        nNeigh = count;
    }
    __syncthreads();

    const double triggerSq = p.trigger * p.trigger;

    for (int n = 0; n < nNeigh; ++n)
    {
        const uint32_t h = neigh[n];
        const uint32_t start = offsets[h];
        const uint32_t end = offsets[h + 1];

        for (uint32_t base = start; base < end; base += TILE)
        {
            const uint32_t tileCount =
                (end - base < static_cast<uint32_t>(TILE)) ? (end - base) : static_cast<uint32_t>(TILE);

            for (uint32_t k = tx; k < tileCount; k += BLOCK_SIZE)
            {
                const uint32_t j = sorted[base + k];
                sj[k] = j;
                sx[k] = states[j].x;
                sy[k] = states[j].y;
                sz[k] = states[j].z;
            }
            __syncthreads();

            for (uint32_t idx = iStart + tx; idx < iEnd; idx += BLOCK_SIZE)
            {
                const uint32_t i = sorted[idx];
                const double xi = states[i].x;
                const double yi = states[i].y;
                const double zi = states[i].z;
                bool hit = false;

                for (uint32_t k = 0; k < tileCount; ++k)
                {
                    const uint32_t j = sj[k];
                    if (j <= i)
                        continue;

                    const double dx = xi - sx[k];
                    const double dy = yi - sy[k];
                    const double dz = zi - sz[k];
                    if (dx * dx + dy * dy + dz * dz <= triggerSq)
                    {
                        states[j].collided = 1;
                        hit = true;
                    }
                }
                if (hit)
                    states[i].collided = 1;
            }
            __syncthreads();
        }
    }
}
// Host : H2D states, cudaMemsetAsync(counts, 0, tableSize*4),
//        propagate -> computeBuckets -> countBuckets -> scanBuckets
//        -> scatterIndices -> findPairs, D2H states (collided).
// Retourne le temps kernel (GpuTimer, hors H2D/D2H).
double broadphaseShared(GpuContext &ctx, std::vector<SatelliteState> &states, BroadPhaseParams params, double elapsedTime)
{
    ctx.init(states, params);
    cudaCheckErrors("init");

    GpuTimer timer;
    timer.begin();

    const int grid = (params.n + BLOCK_SIZE - 1) / BLOCK_SIZE;
    const int gridBlocks = (params.tableSize + BLOCK_SIZE - 1) / BLOCK_SIZE;
    propagateStates<<<grid, BLOCK_SIZE>>>(ctx.d_states, params.n, elapsedTime);
    computeBuckets<<<grid, BLOCK_SIZE>>>(ctx.d_states, params);
    countBuckets<<<grid, BLOCK_SIZE>>>(ctx.d_states, ctx.counts, params);

    scanBlocks<<<gridBlocks, BLOCK_SIZE>>>(ctx.counts, ctx.blockSums, params);
    scanBlockSum<<<1, BLOCK_SIZE>>>(ctx.blockSums, params);
    addBlockPrefix<<<gridBlocks, BLOCK_SIZE>>>(ctx.counts, ctx.blockSums, ctx.offsets, ctx.cursor, params);

    scatterIndices<<<grid, BLOCK_SIZE>>>(ctx.d_states, ctx.cursor, ctx.sorted, params);
    findPairsShared<<<params.tableSize, BLOCK_SIZE>>>(ctx.d_states, ctx.offsets, ctx.sorted, params);
    cudaCheckErrors("kernels");

    double kernelMs = timer.end();

    ctx.D2H(states, params);
    cudaCheckErrors("D2H");

    return kernelMs;
}
