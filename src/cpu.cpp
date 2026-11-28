#include "backend.h"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <random>

namespace imaging {
namespace {
cv::Mat vectorFilter(const cv::Mat &src, bool meanThree) {
    cv::Mat dst = src.clone();
#ifdef _OPENMP
#pragma omp parallel for if (src.total() >= 4096)
#endif
    for (int y = 1; y < src.rows - 1; ++y) {
        for (int x = 1; x < src.cols - 1; ++x) {
            std::array<cv::Vec3b, 9> window;
            for (int row = 0; row < 3; ++row)
                std::copy_n(src.ptr<cv::Vec3b>(y + row - 1) + x - 1, 3, window.begin() + row * 3);
            std::array<int, 9> scores{};
            for (int i = 0; i < 9; ++i)
                for (const auto &other : window)
                    for (int c = 0; c < 3; ++c)
                        scores[i] += std::abs(int(window[i][c]) - int(other[c]));
            if (meanThree) {
                std::array<int, 9> order;
                std::iota(order.begin(), order.end(), 0);
                // Match the historical selection sort, including swaps of equal-score candidates.
                for (int i = 0; i < 3; ++i) {
                    int best = i;
                    for (int j = i + 1; j < 9; ++j)
                        if (scores[order[j]] < scores[order[best]])
                            best = j;
                    std::swap(order[i], order[best]);
                }
                for (int c = 0; c < 3; ++c)
                    dst.at<cv::Vec3b>(y, x)[c] = cv::saturate_cast<uchar>(
                        (window[order[0]][c] + window[order[1]][c] + window[order[2]][c]) / 3.0);
            } else {
                auto best = std::min_element(scores.begin(), scores.end());
                dst.at<cv::Vec3b>(y, x) = window[best - scores.begin()];
            }
        }
    }
    return dst;
}
cv::Mat gray(const cv::Mat &src) {
    if (src.channels() == 1)
        return src;
    cv::Mat out;
    cv::cvtColor(src, out, cv::COLOR_BGR2GRAY);
    return out;
}
cv::Mat histogram(const cv::Mat &src, bool adaptive) {
    std::vector<cv::Mat> hsv;
    cv::Mat value = src;
    if (src.channels() == 3) {
        cv::Mat converted;
        cv::cvtColor(src, converted, cv::COLOR_BGR2HSV);
        cv::split(converted, hsv);
        value = hsv[2];
    }
    cv::Mat out;
    if (adaptive)
        cv::createCLAHE(2.0, {8, 8})->apply(value, out);
    else
        cv::equalizeHist(value, out);
    if (!hsv.empty()) {
        hsv[2] = out;
        cv::Mat merged;
        cv::merge(hsv, merged);
        cv::cvtColor(merged, out, cv::COLOR_HSV2BGR);
    }
    return out;
}
cv::Mat deblur(const cv::Mat &src) {
    cv::Mat input;
    src.convertTo(input, CV_32F, 1.0 / 255);
    cv::Mat estimate = input.clone();
    cv::Mat kernel = cv::getGaussianKernel(9, 2, CV_32F);
    kernel = kernel * kernel.t();
    for (int i = 0; i < 50; ++i) {
        cv::Mat convolved, ratio, update;
        cv::filter2D(estimate, convolved, -1, kernel);
        cv::divide(input, convolved + cv::Scalar::all(1e-6), ratio);
        cv::threshold(ratio, ratio, 5, 5, cv::THRESH_TRUNC);
        cv::filter2D(ratio, update, -1, kernel, {-1, -1}, 0, cv::BORDER_REPLICATE);
        estimate = estimate.mul(update);
        cv::max(estimate, 0., estimate);
        cv::min(estimate, 1., estimate);
    }
    cv::Mat out;
    estimate.convertTo(out, CV_8U, 255);
    return out;
}
} // namespace
cv::Mat processCpu(const cv::Mat &input, const Request &r) {
    // OpenCV neighborhood operators otherwise read outside a submatrix into its parent.
    const cv::Mat src = input.isSubmatrix() ? input.clone() : input;
    cv::Mat out;
    switch (r.operation) {
    case Operation::Vmf:
    case Operation::MeanThree:
        return vectorFilter(src, r.operation == Operation::MeanThree);
    case Operation::Sobel: {
        cv::Mat lum = gray(src), dx, dy;
        cv::Sobel(lum, dx, CV_16S, 1, 0, 3);
        cv::Sobel(lum, dy, CV_16S, 0, 1, 3);
        cv::convertScaleAbs(dx, dx);
        cv::convertScaleAbs(dy, dy);
        cv::addWeighted(dx, .5, dy, .5, 0, out);
        break;
    }
    case Operation::Threshold:
        cv::threshold(gray(src), out, r.threshold, 255, cv::THRESH_BINARY);
        break;
    case Operation::Equalize:
    case Operation::Clahe:
        return histogram(src, r.operation == Operation::Clahe);
    case Operation::Blur:
        cv::GaussianBlur(src, out, {15, 15}, 0);
        break;
    case Operation::Deblur:
        return deblur(src);
    case Operation::Noise: {
        out = src.clone();
        std::mt19937 rng(r.seed);
        for (int y = 0; y < src.rows; ++y) {
            uchar *pixel = out.ptr(y);
            for (int x = 0; x < src.cols; ++x, pixel += src.channels()) {
                if (rng() / (double(rng.max()) + 1) < r.density)
                    for (int c = 0; c < src.channels(); ++c)
                        pixel[c] = (rng() & 1) * 255;
            }
        }
        break;
    }
    default: {
        int method = cv::MORPH_ERODE;
        if (r.operation == Operation::Dilate)
            method = cv::MORPH_DILATE;
        if (r.operation == Operation::Open)
            method = cv::MORPH_OPEN;
        if (r.operation == Operation::Close)
            method = cv::MORPH_CLOSE;
        int side = 2 * r.radius + 1;
        cv::morphologyEx(gray(src), out, method,
                         cv::getStructuringElement(cv::MORPH_RECT, {side, side}));
    }
    }
    return out;
}
} // namespace imaging
