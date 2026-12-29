/****************************************************************************************
 * File:        Satellite.h
 * Authors:     elie.ravoux, naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Structures decrivant un satellite : metadonnees, etat physique POD
 *    partage CPU/GPU et fonctions de hachage/collision.
 ****************************************************************************************/

#ifndef SATELLITE_H
#define SATELLITE_H

#include <type_traits>
#include <string>
#include <cstdint>
#include <cmath>

// nvcc seul connaît ces annotations ; le compilateur host les ignore.
#if defined(__CUDACC__)
#define HD __host__ __device__
#else
#define HD
#endif

HD inline uint32_t computeHash(uint32_t sizeHashTable, uint32_t cx, uint32_t cy, uint32_t cz)
{
    // Combinaison additive par axe + finaliseur (evite les collisions du XOR).
    uint32_t hash = static_cast<uint32_t>(cx) * 0x9e3779b1u + static_cast<uint32_t>(cy) * 0x85ebca77u + static_cast<uint32_t>(cz) * 0xc2b2ae3du;
    hash ^= hash >> 16;
    hash *= 0x7feb352du;
    hash ^= hash >> 15;
    hash *= 0x846ca68bu;
    hash ^= hash >> 16;
    return hash % sizeHashTable;
}

struct SatelliteState
{
    double x, y, z;
    double vx, vy, vz;
    int32_t cx, cy, cz;
    uint32_t collided = 0;
    uint32_t id;   // index in the vector<SatelliteState>
    uint32_t hash; // hash of the cellule

    HD inline void updatePosition(double elapsedTime)
    {
        x += vx * elapsedTime;
        y += vy * elapsedTime;
        z += vz * elapsedTime;
    }

    HD inline void updateHash(uint32_t sizeHashTable, double trigger)
    {
        // Calcul du hash à partir des coordonnées des cellules (cellule (0,0,0) a pour centre (0,0,0))
        const double half = 0.5 * trigger;
        cx = static_cast<int32_t>(std::floor((x + half) / trigger));
        cy = static_cast<int32_t>(std::floor((y + half) / trigger));
        cz = static_cast<int32_t>(std::floor((z + half) / trigger));

        hash = computeHash(sizeHashTable, cx, cy, cz);
    }

    HD inline bool collidesWith(const SatelliteState &other, double trigger) const
    {
        double dx = x - other.x;
        double dy = y - other.y;
        double dz = z - other.z;
        return dx * dx + dy * dy + dz * dz <= trigger * trigger;
    }

    HD inline bool collidesWith(double x, double y, double z, double trigger) const
    {
        double dx = this->x - x;
        double dy = this->y - y;
        double dz = this->z - z;
        return dx * dx + dy * dy + dz * dz <= trigger * trigger;
    }
};

// Garde-fous : si l'un casse, le type n'est plus envoyable sur GPU.
static_assert(std::is_trivially_copyable_v<SatelliteState>,
              "SatelliteState doit rester trivially copyable (cudaMemcpy)");
static_assert(std::is_standard_layout_v<SatelliteState>,
              "SatelliteState doit rester standard layout (layout identique host/device)");
static_assert(sizeof(SatelliteState) == 72,
              "SatelliteState doit faire 72 octets");

struct SatelliteMeta
{
    std::string objectId;
    std::string objectName;
    std::string source;
    std::string regime;
};

struct Satellite
{
    SatelliteMeta metadata;
    SatelliteState state;
};

#endif // SATELLITE_H
