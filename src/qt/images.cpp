#include "images.h"
#include <cmath>
#include "processing.h"
namespace imaging {
cv::Mat importImage(const QImage &image) {
    if (image.isNull())
        return {};
    const bool gray =
        image.format() == QImage::Format_Grayscale8 || image.format() == QImage::Format_Grayscale16 ||
        ((image.format() == QImage::Format_Indexed8 || image.format() == QImage::Format_Mono ||
          image.format() == QImage::Format_MonoLSB) &&
         image.isGrayscale());
    QImage converted = image.convertToFormat(gray ? QImage::Format_Grayscale8 : QImage::Format_BGR888);
    if (converted.isNull())
        return {};
    return cv::Mat(converted.height(), converted.width(), gray ? CV_8UC1 : CV_8UC3, converted.bits(),
                   converted.bytesPerLine())
        .clone();
}
QImage displayImage(const cv::Mat &image) {
    if (image.dims == 2 && (image.type() == CV_32FC1 || image.type() == CV_32FC3)) {
        if (!cv::checkRange(image, true, nullptr, 0., double(std::nextafter(1.f, 2.f))))
            return {};
        cv::Mat bytes;
        image.convertTo(bytes, CV_8U, 255);
        return displayImage(bytes);
    }
    if (!validImage(image))
        return {};
    return QImage(image.data, image.cols, image.rows, qsizetype(image.step[0]),
                  image.channels() == 1 ? QImage::Format_Grayscale8 : QImage::Format_BGR888)
        .copy();
}
} // namespace imaging
