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
__global__ void findPairsShared(SatelliteState *states, const uint32_t *offsets,
                                const uint32_t *sorted, BroadPhaseParams p)
{
    __shared__ double sx[TILE], sy[TILE], sz[TILE];
    __shared__ uint32_t sj[TILE];
    __shared__ uint32_t neigh[27];
    __shared__ int nNeigh;

    // Etape 0 : un bloc par bucket ; bornes du bucket courant dans sorted.
    const int tx = threadIdx.x;
    const int bucket = blockIdx.x;
    const uint32_t iStart = offsets[bucket];
    const uint32_t iEnd = offsets[bucket + 1];
    if (iStart == iEnd)
        return; // condition uniforme dans le bloc (bucket vide)

    // Etape 1 : une passe par cellule distincte du bucket.
    // Un bucket peut contenir plusieurs cellules a cause des collisions de hash.
    for (uint32_t ci = iStart; ci < iEnd; ++ci)
    {
        const SatelliteState ref = states[sorted[ci]];

        // Cellule deja traitee si un objet precedent du bucket a les memes coords.
        bool seen = false;
        for (uint32_t ck = iStart; ck < ci; ++ck)
        {
            const SatelliteState &prev = states[sorted[ck]];
            if (prev.cx == ref.cx && prev.cy == ref.cy && prev.cz == ref.cz)
            {
                seen = true;
                break;
            }
        }
        if (seen)
            continue; // condition uniforme dans le bloc

        // Etape 2 : thread 0 calcule les hashes uniques des 27 cellules
        // voisines de la cellule de ref.
        if (tx == 0)
        {
            int count = 0;
            for (int32_t dx = -1; dx <= 1; ++dx)
            {
                for (int32_t dy = -1; dy <= 1; ++dy)
                {
                    for (int32_t dz = -1; dz <= 1; ++dz)
                    {
                        const uint32_t h = computeHash(p.tableSize, ref.cx + dx,
                                                       ref.cy + dy, ref.cz + dz);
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

        // Etape 3 : parcourt chaque bucket voisin (y compris le bucket courant).
        for (int n = 0; n < nNeigh; ++n)
        {
            const uint32_t h = neigh[n];
            const uint32_t start = offsets[h];
            const uint32_t end = offsets[h + 1];

            // Etape 3a : decoupe le bucket voisin en tuiles de TILE objets.
            for (uint32_t base = start; base < end; base += TILE)
            {
                const uint32_t tileCount =
                    (end - base < static_cast<uint32_t>(TILE)) ? (end - base) : static_cast<uint32_t>(TILE);

                // Etape 3b : charge la tuile (indices et positions) en memoire partagee.
                for (uint32_t k = tx; k < tileCount; k += BLOCK_SIZE)
                {
                    const uint32_t j = sorted[base + k];
                    sj[k] = j;
                    sx[k] = states[j].x;
                    sy[k] = states[j].y;
                    sz[k] = states[j].z;
                }
                __syncthreads(); // tuile prete pour tous les threads

                // Etape 4 : chaque thread traite les objets i du bucket courant
                // (un objet par tour, pas de BLOCK_SIZE) et les compare a la tuile.
                // Seuls les objets i de la cellule de ref sont compares a la tuile.
                for (uint32_t idx = iStart + tx; idx < iEnd; idx += BLOCK_SIZE)
                {
                    const uint32_t i = sorted[idx];
                    const SatelliteState si = states[i];
                    // garantit que chaque objet i parcourt bien les 27 buckets voisins de sa propre cellule
                    if (si.cx != ref.cx || si.cy != ref.cy || si.cz != ref.cz)
                        continue;

                    bool hit = false;
                    for (uint32_t k = 0; k < tileCount; ++k)
                    {
                        const uint32_t j = sj[k];
                        if (j <= i)
                            continue; // auto-collision et paires deja testees

                        if (si.collidesWith(sx[k], sy[k], sz[k], p.trigger))
                        {
                            states[j].collided = 1;
                            hit = true;
                        }
                    }
                    if (hit)
                        states[i].collided = 1;
                }
                __syncthreads(); // avant de reutiliser sj/sx/sy/sz pour la tuile suivante
            }
        }
        __syncthreads(); // protege neigh/nNeigh avant la cellule suivante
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
