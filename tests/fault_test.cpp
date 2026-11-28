#include "processing.h"
#include <iostream>
int main() {
    cv::Mat src(3, 3, CV_8UC3, cv::Scalar::all(17));
    auto result = imaging::process(src, {imaging::Operation::Vmf, imaging::Backend::Cuda});
    std::cout << result.message << '\n';
    return result.actual != imaging::Backend::Cuda || result.error != imaging::Error::Execution ||
           !result.image.empty() || result.message.empty();
}
