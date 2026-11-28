#include <cuda_runtime.h>
#include <cstdio>
__global__ void mark(int *value) { *value = 42; }
int main() {
    int *device = nullptr, host = 0;
    auto status = cudaMalloc(&device,sizeof(int));
    if (status == cudaSuccess) {
        mark<<<1,1>>>(device);
        status = cudaGetLastError();
        if (status == cudaSuccess) status = cudaDeviceSynchronize();
        if (status == cudaSuccess) status = cudaMemcpy(&host,device,sizeof(int),cudaMemcpyDeviceToHost);
        cudaFree(device);
    }
    std::printf("%s; readback %d\n",cudaGetErrorString(status),host);
    return status != cudaSuccess || host != 42;
}
