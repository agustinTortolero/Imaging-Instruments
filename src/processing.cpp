#include "backend.h"
#include <cmath>
#include <limits>
#include <utility>

namespace imaging {
namespace {
constexpr std::pair<Operation, const char *> operations[] = {{Operation::Vmf, "vmf_l1_3x3"},
                                                             {Operation::MeanThree, "mean_three_l1_3x3"},
                                                             {Operation::Sobel, "sobel"},
                                                             {Operation::Threshold, "threshold"},
                                                             {Operation::Equalize, "hist_equalize"},
                                                             {Operation::Clahe, "clahe"},
                                                             {Operation::Blur, "blur"},
                                                             {Operation::Deblur, "deblur"},
                                                             {Operation::Erode, "erode"},
                                                             {Operation::Dilate, "dilate"},
                                                             {Operation::Open, "open"},
                                                             {Operation::Close, "close"},
                                                             {Operation::Noise, "impulse_noise"}};
const char *invalid(const cv::Mat &image, const Request &r) {
    if (!validImage(image))
        return "expected nonempty 2D BGR8 or Gray8 image with valid row stride";
    if (!name(r.operation))
        return "unknown operation";
    switch (r.operation) {
    case Operation::Vmf:
    case Operation::MeanThree:
        if (image.channels() != 3)
            return "vector filters require BGR8";
        break;
    case Operation::Threshold:
        if (r.threshold < 0 || r.threshold > 255)
            return "threshold must be in [0,255]";
        break;
    case Operation::Erode:
    case Operation::Dilate:
    case Operation::Open:
    case Operation::Close:
        if (r.radius < 0 || r.radius > 127)
            return "morphology radius must be in [0,127]";
        break;
    case Operation::Noise:
        if (!std::isfinite(r.density) || r.density < 0 || r.density > 1)
            return "density must be in [0,1]";
        break;
    default:
        break;
    }
    return nullptr;
}
} // namespace
const char *name(Operation op) {
    for (auto entry : operations)
        if (entry.first == op)
            return entry.second;
    return nullptr;
}
std::optional<Operation> operationNamed(const std::string &value) {
    for (auto entry : operations)
        if (entry.second == value)
            return entry.first;
    return {};
}
bool validImage(const cv::Mat &m) {
    if (m.empty() || m.dims != 2 || m.rows <= 0 || m.cols <= 0 ||
        (m.type() != CV_8UC1 && m.type() != CV_8UC3))
        return false;
    const size_t width = size_t(m.cols) * m.elemSize();
    return m.step[1] == m.elemSize() && m.step[0] >= width &&
           (m.rows == 1 ||
            m.step[0] <= (std::numeric_limits<size_t>::max() - width) / size_t(m.rows - 1));
}
Result process(const cv::Mat &input, const Request &r) {
    Result result{r};
    try {
        if (const char *why = invalid(input, r))
            return {r, {}, Error::InvalidInput, why};
        if (r.backend != Backend::Cpu && r.backend != Backend::Cuda && r.backend != Backend::Auto)
            return {r, {}, Error::UnsupportedBackend, "unknown backend"};
        if (r.backend != Backend::Cpu && r.operation == Operation::Vmf) {
#ifdef IMAGING_HAS_CUDA
            std::string detail;
            auto status = cudaAvailability(detail);
            if (status == Error::None) {
                result.actual = Backend::Cuda;
                result.image = vmfCuda(input);
                return result;
            }
            if (r.backend == Backend::Cuda || status != Error::UnsupportedBackend)
                return {r, {}, status, detail};
#endif
        }
        if (r.backend == Backend::Cuda)
            return {r, {}, Error::UnsupportedBackend, "CUDA unavailable for this build or operation"};
        result.actual = Backend::Cpu;
        result.image = processCpu(input, r);
    } catch (const std::exception &e) {
        result.error = Error::Execution;
        result.message = e.what();
    }
    return result;
}
} // namespace imaging
