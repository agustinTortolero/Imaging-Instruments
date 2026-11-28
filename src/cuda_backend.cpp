#include "backend.h"
#include "cuda_vmf.h"
#include <limits>
#include <stdexcept>

namespace imaging {
Error cudaAvailability(std::string &detail) {
    const char *message = nullptr;
    auto status = deviceStatus(message);
    if (message)
        detail = message;
    if (status == DeviceStatus::Unavailable)
        return Error::UnsupportedBackend;
    return status == DeviceStatus::Ready ? Error::None : Error::Execution;
}
cv::Mat vmfCuda(const cv::Mat &input) {
    if (input.total() > std::numeric_limits<size_t>::max() / (3 * sizeof(float)))
        throw std::length_error("VMF float buffer size overflow");
    cv::Mat packed, filtered(input.size(), CV_32FC3), output;
    input.convertTo(packed, CV_32F);
    if (const char *error =
            filterFloats(packed.ptr<float>(), filtered.ptr<float>(), input.rows, input.cols))
        throw std::runtime_error(error);
    filtered.convertTo(output, CV_8U);
    return output;
}
} // namespace imaging
