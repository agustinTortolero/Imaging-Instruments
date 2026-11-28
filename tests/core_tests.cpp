#include "processing.h"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <stdexcept>
using namespace imaging;
#define CHECK(test)                                                                                     \
    do {                                                                                                \
        if (!(test))                                                                                    \
            throw std::runtime_error(#test);                                                            \
    } while (false)

static bool equal(const cv::Mat &a, const cv::Mat &b) {
    return a.size() == b.size() && a.type() == b.type() && cv::norm(a, b, cv::NORM_INF) == 0;
}
// Scalar specification, scores every candidate directly from source coordinates.
static cv::Mat oracle(const cv::Mat &src) {
    cv::Mat expected = src.clone();
    for (int y = 1; y < src.rows - 1; ++y)
        for (int x = 1; x < src.cols - 1; ++x) {
            int minimum = 10000;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    auto candidate = src.at<cv::Vec3b>(y + dy, x + dx);
                    int score = 0;
                    for (int j = -1; j <= 1; ++j)
                        for (int i = -1; i <= 1; ++i)
                            score +=
                                int(cv::norm(candidate, src.at<cv::Vec3b>(y + j, x + i), cv::NORM_L1));
                    if (score < minimum) {
                        minimum = score;
                        expected.at<cv::Vec3b>(y, x) = candidate;
                    }
                }
        }
    return expected;
}
static cv::Mat patch() {
    cv::Mat storage(19, 23, CV_8UC3);
    cv::RNG rng(114);
    rng.fill(storage, cv::RNG::UNIFORM, 0, 256);
    return storage(cv::Rect(1, 1, 17, 13));
}
int main(int argc, char **argv) try {
    CHECK(argc == 2);
    std::string mode = argv[1];
    auto src = patch();
    auto original = src.clone();
    if (mode == "fixture")
        return !cv::imwrite("input.png", src);
    if (mode == "compare")
        return !equal(cv::imread("result.png"), oracle(src));
    if (mode == "unavailable") {
        auto r = process(src, {Operation::Vmf, Backend::Cuda});
        CHECK(r.error == Error::UnsupportedBackend && r.image.empty() && !r.actual);
        CHECK(process(src, {}).actual == Backend::Cpu);
        return 0;
    }
    const Backend backend = mode == "cuda" ? Backend::Cuda : Backend::Cpu;
    Request request{Operation::Vmf, backend};
    CHECK(!src.isContinuous());
    for (auto size : {cv::Size(1, 1), cv::Size(1, 9), cv::Size(7, 2), cv::Size(3, 3), src.size()}) {
        auto roi = src(cv::Rect({0, 0}, size));
        auto r = process(roi, request);
        if (!r)
            throw std::runtime_error(r.message);
        CHECK(r.actual == backend && r.image.data != roi.data && equal(r.image, oracle(roi)));
    }
    std::vector<uchar> buffer(9 * 32, 173);
    cv::Mat padded(9, 7, CV_8UC3, buffer.data(), 32);
    padded.at<cv::Vec3b>(1, 1) = cv::Vec3b::all(0);
    CHECK(equal(process(padded, request).image, oracle(padded)));
    CHECK(buffer.back() == 173);
    cv::Mat parallel(65, 65, CV_8UC3);
    cv::RNG(971).fill(parallel, cv::RNG::UNIFORM, 0, 256);
    CHECK(equal(process(parallel, request).image, oracle(parallel)));
    cv::Mat tie(3, 3, CV_8UC3);
    // Three red, three green, three blue vectors have equal total L1 distance.
    for (int i = 0; i < 9; ++i) {
        cv::Vec3b v(0, 0, 0);
        v[i % 3] = 255;
        tie.at<cv::Vec3b>(i / 3, i % 3) = v;
    }
    CHECK(process(tie, request).image.at<cv::Vec3b>(1, 1) == tie.at<cv::Vec3b>(0, 0));
    CHECK(equal(src, original));
    CHECK(process(cv::Mat(), request).error == Error::InvalidInput);
    CHECK(process(cv::Mat(3, 3, CV_32FC3), request).error == Error::InvalidInput);
    if (backend == Backend::Cuda) {
        cv::Mat tall(524289, 1, CV_8UC3, cv::Scalar::all(0));
        CHECK(equal(process(tall, request).image, tall));
        cv::Mat strip(524289, 3, CV_8UC3, cv::Scalar::all(37));
        strip.at<cv::Vec3b>(524287, 1) = cv::Vec3b::all(255);
        auto result = process(strip, request);
        strip.at<cv::Vec3b>(524287, 1) = cv::Vec3b::all(37);
        CHECK(result && equal(result.image, strip));
        return 0;
    }
    const int values[] = {3, 5, 1, 5, 1, 2, 7, 9, 4};
    for (int i = 0; i < 9; ++i)
        tie.at<cv::Vec3b>(i / 3, i % 3) = cv::Vec3b::all(values[i]);
    CHECK(process(tie, {Operation::MeanThree, Backend::Cpu}).image.at<cv::Vec3b>(1, 1) ==
          cv::Vec3b::all(5));
    cv::Mat ramp(1, 256, CV_8U);
    for (int x = 0; x < 256; ++x)
        ramp.at<uchar>(0, x) = uchar(x);
    auto bin = process(ramp, {Operation::Threshold}).image;
    CHECK(bin.at<uchar>(0, 128) == 0 && bin.at<uchar>(0, 129) == 255);
    CHECK(equal(process(ramp, {Operation::Equalize}).image, ramp));
    CHECK(process(ramp, request).error == Error::InvalidInput);
    CHECK(process(src, {Operation::Sobel, Backend::Cuda}).error == Error::UnsupportedBackend);
    cv::Mat constant(9, 11, CV_8UC3, cv::Scalar(9, 38, 201));
    CHECK(equal(process(constant, request).image, constant));
    CHECK(cv::countNonZero(process(constant, {Operation::Sobel}).image) == 0);
    cv::Mat edge(5, 7, CV_8U, cv::Scalar(0));
    edge.colRange(3, 7).setTo(255);
    auto sobel = process(edge, {Operation::Sobel}).image;
    CHECK(sobel.at<uchar>(2, 2) == 128 && sobel.at<uchar>(2, 0) == 0);
    for (auto op : {Operation::MeanThree, Operation::Sobel, Operation::Threshold, Operation::Clahe,
                    Operation::Equalize, Operation::Deblur, Operation::Blur, Operation::Noise,
                    Operation::Erode, Operation::Dilate, Operation::Open, Operation::Close}) {
        auto r = process(src, {op, Backend::Cpu});
        CHECK(r && r.image.size() == src.size() &&
              equal(r.image, process(original, {op, Backend::Cpu}).image));
        if (op != Operation::MeanThree)
            CHECK(process(ramp, {op, Backend::Cpu}));
    }
    Request bad{Operation::Noise};
    bad.density = std::numeric_limits<double>::quiet_NaN();
    CHECK(process(src, bad).error == Error::InvalidInput);
    bad.operation = Operation::Threshold;
    bad.threshold = 256;
    CHECK(process(src, bad).error == Error::InvalidInput);
    bad.operation = Operation::Open;
    bad.radius = -1;
    CHECK(process(src, bad).error == Error::InvalidInput);
    CHECK(equal(src, original));
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
