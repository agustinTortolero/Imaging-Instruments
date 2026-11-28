#include "impulse_noise.h"
#include <random>

void Impulse_noise::processImage(const cv::Mat &input, cv::Mat &output,
                                 const QMap<QString, QVariant> &) {
    if (!imaging::validImage(input) || !supports(input.type()))
        throw std::invalid_argument("Salt and Pepper requires BGR8");
    cv::Mat noisy = input.clone();
    std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> row(0, input.rows - 1), column(0, input.cols - 1);
    // Preserve the original teaching instrument: sample half as many coordinates
    // as pixels, with replacement, setting all three channels to salt or pepper.
    for (size_t i = 0; i < input.total() / 2; ++i)
        noisy.at<cv::Vec3b>(row(generator), column(generator)) = cv::Vec3b::all((generator() & 1) * 255);
    output = std::move(noisy);
}
