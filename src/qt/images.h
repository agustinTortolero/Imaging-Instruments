#pragma once
#include <QImage>
#include <opencv2/core.hpp>
namespace imaging {
cv::Mat importImage(const QImage &image);
QImage displayImage(const cv::Mat &image);
} // namespace imaging
