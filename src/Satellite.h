/*************************************************************************
                           Satellite  -  description
                             -------------------
    Rôle : toutes les structs décrivant un satellite
*************************************************************************/

#ifndef SATELLITESTATE_H
#define SATELLITESTATE_H

#include <type_traits>
#include <string>
#include <cstdint>

// nvcc seul connaît ces annotations ; le compilateur host les ignore.
#if defined(__CUDACC__)
#define HD __host__ __device__
#else
#define HD
#endif

struct CollisionPair
{
    int32_t satA;
    int32_t satB;
};

struct SatelliteState
{
    double x, y, z;
    double vx, vy, vz;
    uint32_t collided = 0;
    uint32_t _padding;

    HD void updatePosition(double elapsedTime)
    {
        x += vx * elapsedTime;
        y += vy * elapsedTime;
        z += vz * elapsedTime;
    }

    HD bool collidesWith(const SatelliteState &other, double trigger) const
    {
        double dx = x - other.x;
        double dy = y - other.y;
        double dz = z - other.z;
        return dx * dx + dy * dy + dz * dz <= trigger * trigger;
    }
};

// Garde-fous : si l'un casse, le type n'est plus envoyable sur GPU.
static_assert(std::is_trivially_copyable_v<SatelliteState>,
              "SatelliteState doit rester trivially copyable (cudaMemcpy)");
static_assert(std::is_standard_layout_v<SatelliteState>,
              "SatelliteState doit rester standard layout (layout identique host/device)");
static_assert(sizeof(SatelliteState) == 56,
              "SatelliteState doit faire 56 octets (6 doubles, 1 bool, avec padding)");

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

#endif // SATELLITESTATE_H
