#pragma once
#include "processing.h"

namespace imaging {
cv::Mat processCpu(const cv::Mat &input, const Request &request);
// CUDA functions are linked exclusively in CUDA-enabled configurations.
Error cudaAvailability(std::string &detail);
cv::Mat vmfCuda(const cv::Mat &input);
} // namespace imaging
