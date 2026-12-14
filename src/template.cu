/****************************************************************************************
 * File:        template.cu
 * Author:      naknin
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    CUDA starter template: host/device allocation, host-to-device transfer,
 *    kernel launch, GPU timing and result verification.
 *    Replace the kernel body and the data setup with the exercise content.
 *
 * Compilation:
 *    nvcc -arch=sm_86 -o template template.cu
 *
 * Usage:
 *    ./template
 *    template.exe
 ****************************************************************************************/

#include <stdio.h>
#include <cuda_runtime.h>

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

// ---- modifiable: problem size and launch configuration ----
const int N = 1 << 20;         // number of elements
const int block_size = 256;    // CUDA max is 1024 threads per block

// ---- modifiable: kernel ----
__global__ void kernel(const float *a, float *b, int n)
{
  int idx = threadIdx.x + blockDim.x * blockIdx.x;
  if (idx < n)
    b[idx] = a[idx] + 1.0f;    // example: b = a + 1
}

int main()
{
  size_t bytes = N * sizeof(float);

  // host memory
  float *h_a = new float[N];
  float *h_b = new float[N];
  for (int i = 0; i < N; i++)
    h_a[i] = (float)i;

  // device memory
  float *d_a, *d_b;
  cudaMalloc((void **)&d_a, bytes);
  cudaMalloc((void **)&d_b, bytes);
  cudaCheckErrors("cudaMalloc failure");

  cudaMemcpy(d_a, h_a, bytes, cudaMemcpyHostToDevice);
  cudaCheckErrors("cudaMemcpy H2D failure");

  // launch
  int grid_size = (N + block_size - 1) / block_size;

  cudaEvent_t start, stop;
  cudaEventCreate(&start);
  cudaEventCreate(&stop);
  cudaEventRecord(start);
  kernel<<<grid_size, block_size>>>(d_a, d_b, N);
  cudaEventRecord(stop);
  cudaEventSynchronize(stop);
  cudaCheckErrors("kernel launch failure");

  float elapsed_ms = 0.0f;
  cudaEventElapsedTime(&elapsed_ms, start, stop);
  printf("kernel time: %.3f ms\n", elapsed_ms);

  // copy results back
  cudaMemcpy(h_b, d_b, bytes, cudaMemcpyDeviceToHost);
  cudaCheckErrors("cudaMemcpy D2H failure");

  // verify
  bool ok = true;
  for (int i = 0; i < N; i++)
    if (h_b[i] != h_a[i] + 1.0f)
    {
      ok = false;
      break;
    }
  printf("%s\n", ok ? "PASSED" : "FAILED");

  // cleanup
  cudaEventDestroy(start);
  cudaEventDestroy(stop);
  cudaFree(d_a);
  cudaFree(d_b);
  delete[] h_a;
  delete[] h_b;

  return ok ? 0 : -1;
}
