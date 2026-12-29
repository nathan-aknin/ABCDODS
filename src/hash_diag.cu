/****************************************************************************************
 * File:        hash_diag.cu
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Diagnostic de la table de hachage : distribution des buckets (counts
 *    apres countBuckets, D2H) pour plusieurs tailles de table et plusieurs
 *    fonctions de hachage, en separant collisions de hash et cellules denses.
 ****************************************************************************************/

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include <cuda_runtime.h>

#include "broadphase.h"
#include "const.h"

// Melange fort (finaliseur type splitmix) pour casser les motifs du XOR.
HD inline uint32_t hashMix32(uint32_t h)
{
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}

// mode 0 : ancien XOR ; mode 1 : XOR + melange ; mode 2 : hash actuel.
HD inline uint32_t computeHashMode(int mode, uint32_t size, int32_t cx, int32_t cy, int32_t cz)
{
    const uint32_t ux = static_cast<uint32_t>(cx);
    const uint32_t uy = static_cast<uint32_t>(cy);
    const uint32_t uz = static_cast<uint32_t>(cz);
    if (mode == 0)
        return ((ux * 73856093u) ^ (uy * 19349663u) ^ (uz * 83492791u)) % size;
    if (mode == 1)
        return hashMix32((ux * 73856093u) ^ (uy * 19349663u) ^ (uz * 83492791u)) % size;
    return computeHash(size, ux, uy, uz);
}

// Calcule cellules et hash dans states pour un mode donne.
__global__ void diagComputeBuckets(SatelliteState *states, int n, double trigger,
                                   uint32_t tableSize, int mode)
{
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n)
        return;
    SatelliteState &s = states[i];
    const double half = 0.5 * trigger;
    s.cx = static_cast<int32_t>(floor((s.x + half) / trigger));
    s.cy = static_cast<int32_t>(floor((s.y + half) / trigger));
    s.cz = static_cast<int32_t>(floor((s.z + half) / trigger));
    s.hash = computeHashMode(mode, tableSize, s.cx, s.cy, s.cz);
}

namespace
{
const char *hashModeName(int mode)
{
    static const char *names[] = {"old-xor", "xor+mix", "current"};
    return names[mode];
}

struct Cell
{
    int32_t x, y, z;
};

inline bool sameCell(const Cell &a, const Cell &b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

struct Entry
{
    uint32_t bucket;
    Cell cell;
};

struct BucketStat
{
    uint32_t bucket;
    uint32_t objects;
    uint32_t cells;
};
} // namespace

// Instrumentation hors benchmark : H2D states, diagComputeBuckets + countBuckets,
// D2H counts, puis statistiques d'occupation et de collisions.
void diagnoseHash(const std::vector<SatelliteState> &states, double trigger)
{
    const int n = static_cast<int>(states.size());
    if (n == 0 || trigger <= 0.0)
        return;

    const int ratios[] = {2, 4, 8};
    const int maxRatio = 8;
    const int grid = (n + BLOCK_SIZE - 1) / BLOCK_SIZE;

    SatelliteState *d_states = nullptr;
    uint32_t *d_counts = nullptr;
    const uint32_t maxTable = static_cast<uint32_t>(n) * maxRatio;
    cudaMalloc(&d_states, n * sizeof(SatelliteState));
    cudaMalloc(&d_counts, maxTable * sizeof(uint32_t));
    cudaMemcpy(d_states, states.data(), n * sizeof(SatelliteState), cudaMemcpyHostToDevice);

    std::vector<Cell> cells(n);
    const double half = 0.5 * trigger;
    for (int i = 0; i < n; ++i)
    {
        cells[i] = {
            static_cast<int32_t>(std::floor((states[i].x + half) / trigger)),
            static_cast<int32_t>(std::floor((states[i].y + half) / trigger)),
            static_cast<int32_t>(std::floor((states[i].z + half) / trigger))};
    }

    std::vector<uint32_t> h_counts(maxTable);
    std::vector<Entry> entries(n);
    std::vector<BucketStat> bstats;
    bstats.reserve(n);

    for (int mode = 0; mode < 3; ++mode)
    {
        for (int ratio : ratios)
        {
            const uint32_t tableSize = static_cast<uint32_t>(n) * ratio;
            BroadPhaseParams p{n, trigger, tableSize,
                               (tableSize + BLOCK_SIZE - 1) / BLOCK_SIZE};

            cudaMemset(d_counts, 0, tableSize * sizeof(uint32_t));
            diagComputeBuckets<<<grid, BLOCK_SIZE>>>(d_states, n, trigger, tableSize, mode);
            countBuckets<<<grid, BLOCK_SIZE>>>(d_states, d_counts, p);
            cudaCheckErrors("hash-diag kernels");
            cudaMemcpy(h_counts.data(), d_counts, tableSize * sizeof(uint32_t),
                       cudaMemcpyDeviceToHost);
            cudaCheckErrors("hash-diag D2H counts");

            uint32_t maxBucket = 0;
            uint32_t empty = 0;
            for (uint32_t b = 0; b < tableSize; ++b)
            {
                if (h_counts[b] == 0)
                    ++empty;
                if (h_counts[b] > maxBucket)
                    maxBucket = h_counts[b];
            }

            for (int i = 0; i < n; ++i)
                entries[i] = {computeHashMode(mode, tableSize, cells[i].x, cells[i].y, cells[i].z),
                              cells[i]};
            std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
                if (a.bucket != b.bucket)
                    return a.bucket < b.bucket;
                if (a.cell.x != b.cell.x)
                    return a.cell.x < b.cell.x;
                if (a.cell.y != b.cell.y)
                    return a.cell.y < b.cell.y;
                return a.cell.z < b.cell.z;
            });

            bstats.clear();
            uint32_t maxObjectsPerCell = 0;
            std::size_t i = 0;
            while (i < entries.size())
            {
                const uint32_t b = entries[i].bucket;
                std::size_t j = i;
                uint32_t cellsInBucket = 0;
                while (j < entries.size() && entries[j].bucket == b)
                {
                    std::size_t k = j;
                    while (k < entries.size() && entries[k].bucket == b &&
                           sameCell(entries[k].cell, entries[j].cell))
                        ++k;
                    maxObjectsPerCell =
                        std::max(maxObjectsPerCell, static_cast<uint32_t>(k - j));
                    ++cellsInBucket;
                    j = k;
                }
                bstats.push_back({b, h_counts[b], cellsInBucket});
                i = j;
            }

            uint32_t collidingBuckets = 0;
            uint32_t maxCellsPerBucket = 0;
            for (const BucketStat &s : bstats)
            {
                if (s.cells > 1)
                    ++collidingBuckets;
                maxCellsPerBucket = std::max(maxCellsPerBucket, s.cells);
            }
            std::sort(bstats.begin(), bstats.end(), [](const BucketStat &a, const BucketStat &b) {
                return a.objects != b.objects ? a.objects > b.objects : a.bucket < b.bucket;
            });

            const std::size_t top = std::min<std::size_t>(10, bstats.size());
            const char *verdict = (top > 0 && bstats[0].cells > 1) ? "hash-collisions"
                                                                   : "dense-cells";
            printf("hash=%-7s ratio=%d table=%u max=%u mean=%.2f empty=%u "
                   "hashCollBuckets=%u maxCells/bucket=%u maxObjects/cell=%u cause=%s\n",
                   hashModeName(mode), ratio, tableSize, maxBucket,
                   static_cast<double>(n) / tableSize, empty, collidingBuckets,
                   maxCellsPerBucket, maxObjectsPerCell, verdict);
            printf("  top10 (bucket:objects[distinctCells]):");
            for (std::size_t t = 0; t < top; ++t)
                printf(" %u:%u[%u]", bstats[t].bucket, bstats[t].objects, bstats[t].cells);
            printf("\n");
        }
    }

    cudaFree(d_states);
    cudaFree(d_counts);
}
