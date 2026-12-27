/****************************************************************************************
 * File:        broadphase_global.cu
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Broad-phase via grille/hash en memoire globale.
 ****************************************************************************************/

#include <stdio.h>
#include <cuda_runtime.h>

#include "types.h"

const int block_size = 256;

// error checking macro
#define cudaCheckErrors(msg)                             \
  do                                                     \
  {                                                      \
    cudaError_t __err = cudaGetLastError();              \
    if (__err != cudaSuccess)                            \
    {                                                    \
      fprintf(stderr, "Fatal error: %s (%s at %s:%d)\n", \
              msg, cudaGetErrorString(__err),            \
              __FILE__, __LINE__);                       \
      fprintf(stderr, "*** FAILED - ABORTING\n");        \
      exit(1);                                           \
    }                                                    \
  } while (0)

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

// v1 : 1 seul thread, boucle sequentielle
// offsets[0] = 0 ; offsets[b+1] = offsets[b] + counts[b] ; cursor[b] = offsets[b]
// Somme préfixée exclusive des compteurs : début de chaque bucket dans sorted.
__global__ void scanBuckets(const uint32_t *counts, uint32_t *offsets, uint32_t *cursor,
                            uint32_t tableSize)
{
  offsets[0] = 0u;
  for (uint32_t b = 1; b < tableSize; b++)
  {
    offsets[b + 1] = offsets[b] + counts[b];
    cursor[b] = offsets[b];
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

// Broad-phase : teste chaque objet contre les objets des buckets voisins et
// marque les deux objets en collision (drapeau dans states, pas de liste).
__global__ void findPairs(SatelliteState *states, const uint32_t *offsets,
                          const uint32_t *sorted, BroadPhaseParams p)
{
  for (long unsigned int i = 0; i < p.n; ++i)
  {
    const int32_t cxS1 = states[i].cx;
    const int32_t cyS1 = states[i].cy;
    const int32_t czS1 = states[i].cz;

    for (int32_t dx = -1; dx <= 1; ++dx)
    {
      for (int32_t dy = -1; dy <= 1; ++dy)
      {
        for (int32_t dz = -1; dz <= 1; ++dz)
        {
          uint32_t s2Hash = computeHash(p.tableSize, cxS1 + dx, cyS1 + dy, czS1 + dz);
          uint32_t start = offsets[s2Hash];
          uint32_t end = offsets[s2Hash + 1];

          for (uint32_t k = start; k < end; ++k)
          {
            uint32_t j = sorted[k];
            if (j == static_cast<uint32_t>(i))
              continue;

            if (states[i].collidesWith(states[j], p.trigger))
            {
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
void broadphaseGlobal(std::vector<SatelliteState> &states, BroadPhaseParams params, double elapsedTime)
{
  SatelliteState *d_states = nullptr;
  uint32_t *counts = nullptr, *offsets = nullptr, *cursor = nullptr, *sorted = nullptr;

  cudaMalloc(&d_states, params.n * sizeof(SatelliteState));
  cudaMalloc(&counts, params.tableSize * sizeof(uint32_t));
  cudaMalloc(&offsets, (params.tableSize + 1) * sizeof(uint32_t));
  cudaMalloc(&cursor, params.tableSize * sizeof(uint32_t));
  cudaMalloc(&sorted, params.n * sizeof(uint32_t));
  cudaCheckErrors("cudaMalloc");

  cudaMemcpy(d_states, states.data(), params.n * sizeof(SatelliteState),
             cudaMemcpyHostToDevice);
  cudaMemset(counts, 0, params.tableSize * sizeof(uint32_t));
  cudaCheckErrors("init");

  const int grid = (params.n + block_size - 1) / block_size;
  propagateStates<<<grid, block_size>>>(d_states, params.n, elapsedTime);
  computeBuckets<<<grid, block_size>>>(d_states, params);
  countBuckets<<<grid, block_size>>>(d_states, counts, params);
  scanBuckets<<<1, 1>>>(counts, offsets, cursor, params.tableSize);
  scatterIndices<<<grid, block_size>>>(d_states, cursor, sorted, params);
  findPairs<<<grid, block_size>>>(d_states, offsets, sorted, params);
  cudaCheckErrors("kernels");

  cudaMemcpy(states.data(), d_states, params.n * sizeof(SatelliteState),
             cudaMemcpyDeviceToHost);
  cudaCheckErrors("D2H");

  cudaFree(d_states);
  cudaFree(counts);
  cudaFree(offsets);
  cudaFree(cursor);
  cudaFree(sorted);
}
