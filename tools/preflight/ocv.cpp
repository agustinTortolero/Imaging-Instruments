#include <opencv2/imgproc.hpp>
int main() {
    cv::Mat src(2,3,CV_8UC1,cv::Scalar(129)), out;
    cv::threshold(src,out,128,255,cv::THRESH_BINARY);
    return cv::countNonZero(out) != 6;
}
