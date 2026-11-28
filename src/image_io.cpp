#include "image_io.h"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <fstream>
#include <limits>
namespace imaging {
cv::Mat readImage(const std::filesystem::path &path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        return {};
    const auto size = file.tellg();
    if (size <= 0 || size > std::numeric_limits<int>::max())
        return {};
    std::vector<uchar> encoded(static_cast<size_t>(size));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char *>(encoded.data()), size))
        return {};
    auto image = cv::imdecode(encoded, cv::IMREAD_UNCHANGED);
    if (image.empty() || (image.depth() != CV_8U && image.depth() != CV_16U))
        return {};
    if (image.depth() == CV_16U)
        image.convertTo(image, CV_8U, 1.0 / 257);
    if (image.channels() == 4)
        cv::cvtColor(image, image, cv::COLOR_BGRA2BGR);
    return image.channels() == 3 || image.channels() == 1 ? image : cv::Mat{};
}
} // namespace imaging
