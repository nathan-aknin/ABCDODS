/****************************************************************************************
 * File:        broadphase_global.cu
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Broad-phase via grille/hash en memoire globale.
 ****************************************************************************************/

#include <cuda_runtime.h>

#include "broadphase.h"
#include "gpu_context.cuh"
#include "benchmark.h"
#include "const.h"

// Broad-phase : teste chaque objet contre les objets des buckets voisins et
// marque les deux objets en collision (drapeau dans states, pas de liste).
__global__ void findPairsGlobal(SatelliteState *states, const uint32_t *offsets,
                                const uint32_t *sorted, BroadPhaseParams p)
{
  int i = threadIdx.x + blockDim.x * blockIdx.x;
  if (i >= p.n)
    return;
  SatelliteState s1 = states[i];
  const int32_t cxS1 = s1.cx;
  const int32_t cyS1 = s1.cy;
  const int32_t czS1 = s1.cz;

  for (int32_t dx = -1; dx <= 1; ++dx)
  {
    for (int32_t dy = -1; dy <= 1; ++dy)
    {
      for (int32_t dz = -1; dz <= 1; ++dz)
      {
        // demi-espace lexicographique pour reduire le nombre de voisins de 26 à 13 + cellule courante
        const bool self = (dx == 0 && dy == 0 && dz == 0);
        if (self || dx > 0 || (dx == 0 && dy > 0) || (dx == 0 && dy == 0 && dz > 0))
        {
          uint32_t s2Hash = computeHash(p.tableSize, cxS1 + dx, cyS1 + dy, czS1 + dz);
          uint32_t start = offsets[s2Hash];
          uint32_t end = offsets[s2Hash + 1];
          const uint32_t ui = static_cast<uint32_t>(i);

          for (uint32_t k = start; k < end; ++k)
          {
            uint32_t j = sorted[k];
            // Cellule courante : j > i (pas d'auto-collision ni de doublon).
            // Voisin du demi-espace : pas de filtre j > i, seulement j != i.
            if (self ? (j <= ui) : (j == ui))
              continue;
            SatelliteState s2 = states[j];

            if (s1.collidesWith(s2, p.trigger))
            {
              s1.collided = 1;
              states[i].collided = 1;
              states[j].collided = 1;
            }
          }
        }
      }
    }
  }
}

// Host : H2D states, cudaMemsetAsync(counts, 0, tableSize*4),
//        propagate -> computeBuckets -> countBuckets -> scanBuckets
//        -> scatterIndices -> findPairs, D2H states (collided).
// Retourne le temps kernel (GpuTimer, hors H2D/D2H).
double broadphaseGlobal(GpuContext &ctx, std::vector<SatelliteState> &states, BroadPhaseParams params, double elapsedTime)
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
  findPairsGlobal<<<grid, BLOCK_SIZE>>>(ctx.d_states, ctx.offsets, ctx.sorted, params);
  cudaCheckErrors("kernels");

  double kernelMs = timer.end();

  ctx.D2H(states, params);
  cudaCheckErrors("D2H");

  return kernelMs;
}
