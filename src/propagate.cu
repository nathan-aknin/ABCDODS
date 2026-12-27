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

// Avance la position de chaque objet d'un pas de temps (drift lineaire).
// 1 thread par objet ; sortie immediate si idx >= n.
__global__ void propagateStates(SatelliteState *states, int n, double elapsedTime)
{
    int idx = threadIdx.x + blockDim.x * blockIdx.x;
    if (idx < n)
        states[idx].updatePosition(elapsedTime);
}
