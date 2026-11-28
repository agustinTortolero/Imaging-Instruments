#pragma once
#include <filesystem>
#include <opencv2/core.hpp>
namespace imaging {
// Load a file into owned BGR8/Gray8. Alpha is discarded, unsigned 16-bit
// channels are rounded from [0,65535] to [0,255]. Unsupported formats return empty.
cv::Mat readImage(const std::filesystem::path &path);
} // namespace imaging
