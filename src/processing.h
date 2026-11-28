#pragma once
#include <opencv2/core.hpp>
#include <optional>
#include <string>

namespace imaging {
enum class Operation {
    Vmf,
    MeanThree,
    Sobel,
    Threshold,
    Equalize,
    Clahe,
    Blur,
    Deblur,
    Erode,
    Dilate,
    Open,
    Close,
    Noise,
    Custom
};
enum class Backend { Auto, Cpu, Cuda };
enum class Error { None, InvalidInput, UnsupportedBackend, Execution };

struct Request {
    Operation operation = Operation::Vmf;
    Backend backend = Backend::Auto;
    int threshold = 128;
    int radius = 3;
    double density = 0.1;
    unsigned seed = 1;
    std::string instrument; // Custom module identity, populated by the Qt adapter.
};
struct Result {
    Request request;
    std::optional<Backend> actual;
    Error error = Error::None;
    std::string message;
    cv::Mat image;
    explicit operator bool() const { return error == Error::None && !image.empty(); }
};

Result process(const cv::Mat &input, const Request &request);
bool validImage(const cv::Mat &image);
const char *name(Operation op);
std::optional<Operation> operationNamed(const std::string &name);
} // namespace imaging
