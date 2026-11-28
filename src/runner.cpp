#include "processing.h"
#include <opencv2/imgcodecs.hpp>
#include "image_io.h"
#include <iostream>

int main(int argc, char **argv) {
    if (argc != 5) {
        std::cerr << "Usage: imaging-run OP cpu|cuda|auto INPUT OUTPUT\n";
        return 2;
    }
    using namespace imaging;
    auto op = operationNamed(argv[1]);
    std::string backend = argv[2];
    if (!op || (backend != "auto" && backend != "cpu" && backend != "cuda")) {
        std::cerr << "Unknown operation or backend\n";
        return 2;
    }
    try {
        auto src = readImage(argv[3]);
        auto result = process(src, {*op, backend == "cpu"    ? Backend::Cpu
                                         : backend == "cuda" ? Backend::Cuda
                                                             : Backend::Auto});
        if (!result) {
            std::cerr << result.message << '\n';
            return 1;
        }
        if (!cv::imwrite(argv[4], result.image)) {
            std::cerr << "Could not write output\n";
            return 1;
        }
        std::cout << name(*op) << " requested=" << backend
                  << " actual=" << (result.actual == Backend::Cuda ? "cuda" : "cpu") << '\n';
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
