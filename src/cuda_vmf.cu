#include "cuda_vmf.h"
#include <cuda_runtime.h>
#include <limits>

namespace imaging {
namespace {
struct Buffer {
    float *data = nullptr;
    Buffer() = default;
    Buffer(const Buffer &) = delete;
    Buffer &operator=(const Buffer &) = delete;
    ~Buffer() {
        if (data)
            cudaFree(data);
    }
};
__global__ void vmf(const float *src, float *dst, int rows, int cols, unsigned firstRow) {
    const unsigned y = firstRow + blockIdx.y * blockDim.y + threadIdx.y;
    const unsigned x = blockIdx.x * blockDim.x + threadIdx.x;
    if (y >= rows || x >= cols)
        return;
    const size_t pixel = (size_t(y) * cols + x) * 3;
    if (y == 0 || x == 0 || y == rows - 1 || x == cols - 1) {
        for (int c = 0; c < 3; ++c)
            dst[pixel + c] = src[pixel + c];
        return;
    }
    float window[9][3], scores[9]{};
    int positions[9];
    for (int i = 0; i < 9; ++i) {
        size_t index = ((size_t(y - 1) + i / 3) * cols + x - 1 + i % 3) * 3;
        for (int c = 0; c < 3; ++c)
            window[i][c] = src[index + c];
        positions[i] = i;
    }
    for (int i = 0; i < 9; ++i)
        for (int j = 0; j < 9; ++j)
            for (int c = 0; c < 3; ++c)
                scores[i] += fabsf(window[i][c] - window[j][c]);
    // Retain the original full selection sort for the float-transfer baseline.
    for (int i = 0; i < 8; ++i) {
        int best = i;
        for (int j = i + 1; j < 9; ++j)
            if (scores[positions[j]] < scores[positions[best]])
                best = j;
        int tmp = positions[best];
        positions[best] = positions[i];
        positions[i] = tmp;
    }
    for (int c = 0; c < 3; ++c)
        dst[pixel + c] = window[positions[0]][c];
}
} // namespace
DeviceStatus deviceStatus(const char *&message) noexcept {
    int count = 0;
    auto status = cudaGetDeviceCount(&count);
    if (status == cudaErrorNoDevice || status == cudaErrorInsufficientDriver ||
        (status == cudaSuccess && !count)) {
        message = "No usable CUDA device or driver";
        return DeviceStatus::Unavailable;
    }
    message = status == cudaSuccess ? nullptr : cudaGetErrorString(status);
    return message ? DeviceStatus::Failed : DeviceStatus::Ready;
}
const char *filterFloats(const float *input, float *output, int rows, int cols) noexcept {
    if (!input || !output || rows <= 0 || cols <= 0 ||
        size_t(rows) > std::numeric_limits<size_t>::max() / sizeof(float) / 3 / size_t(cols))
        return "Invalid VMF float buffer or dimensions";
    const size_t bytes = size_t(rows) * cols * 3 * sizeof(float);
    dim3 grid((unsigned(cols) + 7) / 8, (unsigned(rows) + 7) / 8);
    int device;
    cudaDeviceProp properties;
    auto status = cudaGetDevice(&device);
    if (status == cudaSuccess)
        status = cudaGetDeviceProperties(&properties, device);
    if (status != cudaSuccess)
        return cudaGetErrorString(status);
    const unsigned blockRowsPerLaunch = static_cast<unsigned>(properties.maxGridSize[1]);
    Buffer in, out;
    status = cudaMalloc(&in.data, bytes);
    size_t outputBytes = bytes;
#ifdef IMAGING_TEST_ALLOCATION_FAILURE
    // Exercise the second allocation failure on real hardware in the fault-test binary.
    outputBytes = std::numeric_limits<size_t>::max();
#endif
    if (status == cudaSuccess)
        status = cudaMalloc(&out.data, outputBytes);
    if (status == cudaSuccess)
        status = cudaMemcpy(in.data, input, bytes, cudaMemcpyHostToDevice);
    if (status != cudaSuccess)
        return cudaGetErrorString(status);
    cudaError_t launch = cudaSuccess;
    for (unsigned firstBlock = 0; firstBlock < grid.y && launch == cudaSuccess;) {
        unsigned count = grid.y - firstBlock;
        if (count > blockRowsPerLaunch)
            count = blockRowsPerLaunch;
        vmf<<<dim3(grid.x, count), dim3(8, 8)>>>(in.data, out.data, rows, cols, firstBlock * 8);
        launch = cudaGetLastError();
        firstBlock += count;
    }
    status = cudaDeviceSynchronize();
    if (launch != cudaSuccess)
        return cudaGetErrorString(launch);
    if (status == cudaSuccess)
        status = cudaMemcpy(output, out.data, bytes, cudaMemcpyDeviceToHost);
    return status == cudaSuccess ? nullptr : cudaGetErrorString(status);
}
} // namespace imaging
