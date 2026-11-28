#pragma once
#include <cstddef>

// Private link-time interface. Pointers refer to contiguous, non-overlapping
// float BGR buffers with byte-valued samples. Caller publishes on success only.
namespace imaging {
enum class DeviceStatus { Ready, Unavailable, Failed };
DeviceStatus deviceStatus(const char *&message) noexcept;
const char *filterFloats(const float *input, float *output, int rows, int cols) noexcept;
} // namespace imaging
