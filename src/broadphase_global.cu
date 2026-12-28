/****************************************************************************************
 * File:        broadphase_global.cu
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Broad-phase via grille/hash en memoire globale.
 ****************************************************************************************/

#include <cstdio>
#include <cstdlib>
#include <cuda_runtime.h>

#include "broadphase.h"
#include "gpu_context.cuh"
#include "benchmark.h"
#include "const.h"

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

// Broad-phase : teste chaque objet contre les objets des buckets voisins et
// marque les deux objets en collision (drapeau dans states, pas de liste).
__global__ void findPairs(SatelliteState *states, const uint32_t *offsets,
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
        uint32_t s2Hash = computeHash(p.tableSize, cxS1 + dx, cyS1 + dy, czS1 + dz);
        uint32_t start = offsets[s2Hash];
        uint32_t end = offsets[s2Hash + 1];

        for (uint32_t k = start; k < end; ++k)
        {
          uint32_t j = sorted[k];
          if (j <= static_cast<uint32_t>(i))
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
  findPairs<<<grid, BLOCK_SIZE>>>(ctx.d_states, ctx.offsets, ctx.sorted, params);
  cudaCheckErrors("kernels");

  double kernelMs = timer.end();

  ctx.D2H(states, params);
  cudaCheckErrors("D2H");

  return kernelMs;
}
