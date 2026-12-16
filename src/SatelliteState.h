/*************************************************************************
                           SatelliteState  -  description
                             -------------------
    Rôle : état physique minimal d'un objet, partagé CPU / GPU.
           POD strictement (24 octets) : copiable tel quel en mémoire device.
*************************************************************************/

#ifndef SATELLITESTATE_H
#define SATELLITESTATE_H

#include <type_traits>

// nvcc seul connaît ces annotations ; le compilateur host les ignore.
#if defined(__CUDACC__)
#define HD __host__ __device__
#else
#define HD
#endif

struct SatelliteState
{
    float x, y, z;
    float vx, vy, vz;

    HD void updatePosition(float elapsedTime)
    {
        x += vx * elapsedTime;
        y += vy * elapsedTime;
        z += vz * elapsedTime;
    }

    HD bool collidesWith(const SatelliteState &other, float trigger) const
    {
        float dx = x - other.x;
        float dy = y - other.y;
        float dz = z - other.z;
        return dx * dx + dy * dy + dz * dz <= trigger * trigger;
    }
};

// Garde-fous : si l'un casse, le type n'est plus envoyable sur GPU.
static_assert(std::is_trivially_copyable_v<SatelliteState>,
              "SatelliteState doit rester trivially copyable (cudaMemcpy)");
static_assert(std::is_standard_layout_v<SatelliteState>,
              "SatelliteState doit rester standard layout (layout identique host/device)");
static_assert(sizeof(SatelliteState) == 24,
              "SatelliteState doit faire 24 octets (6 floats, sans padding)");

#endif // SATELLITESTATE_H
