#include "plugin_interface.h"
#include "controller.h"
#include "qt/images.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QMimeData>
#include <QProcess>
#include <QSemaphore>
#include <QTemporaryDir>
#include <QTimer>
#include <opencv2/imgcodecs.hpp>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <thread>
using namespace imaging;
#define CHECK(test)                                                                                     \
    do {                                                                                                \
        if (!(test))                                                                                    \
            throw std::runtime_error(#test);                                                            \
    } while (false)
static void until(std::function<bool()> condition) {
    QElapsedTimer clock;
    clock.start();
    while (!condition() && clock.elapsed() < 10000) {
        QApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(1);
    }
    CHECK(condition());
}
static bool equal(const cv::Mat &a, const cv::Mat &b) {
    return a.type() == b.type() && a.size() == b.size() && cv::norm(a, b, cv::NORM_INF) == 0;
}
static void formats() {
    cv::Mat gray(3, 5, CV_8U, cv::Scalar(87));
    CHECK(equal(gray, importImage(imaging::displayImage(gray))));
    for (int channels : {1, 3}) {
        cv::Mat f(1, 3, CV_MAKETYPE(CV_32F, channels), cv::Scalar::all(.5));
        f.ptr<float>()[0] = 0;
        f.ptr<float>()[1] = 1;
        auto bytes = importImage(imaging::displayImage(f));
        CHECK(!bytes.empty() && bytes.ptr()[0] == 0 && bytes.ptr()[1] == 255 && bytes.ptr()[2] == 128);
        for (float bad : {std::nextafter(1.f, 2.f), -0.1f, std::numeric_limits<float>::quiet_NaN()}) {
            f.ptr<float>()[1] = bad;
            CHECK(imaging::displayImage(f).isNull());
        }
    }
}
static void workerTests() {
    Worker worker;
    cv::Mat src(3, 3, CV_8UC3, cv::Scalar::all(42));
    QSemaphore entered, release;
    std::atomic<int> runs{0}, captured{-1}, delivered{0};
    auto job = [&](const cv::Mat &snapshot) {
        ++runs;
        entered.release();
        if (!release.tryAcquire(1, 5000))
            throw std::runtime_error("test job timed out");
        captured = snapshot.ptr()[0];
        return process(snapshot, {Operation::Vmf, Backend::Cpu});
    };
    worker.submit(src, job, [&](Result) { delivered = 100; });
    CHECK(entered.tryAcquire(1, 4000));
    src.setTo(7);
    bool heartbeat = false;
    QTimer::singleShot(0, [&] { heartbeat = true; });
    until([&] { return heartbeat; });
    for (int i = 0; i < 16; ++i)
        worker.submit(
            src,
            [&](const cv::Mat &input) {
                ++runs;
                return process(input, {Operation::Sobel});
            },
            [&](Result r) {
                CHECK(r);
                ++delivered;
            });
    release.release();
    until([&] { return delivered != 0; });
    CHECK(runs == 2 && delivered == 1 && captured == 42);
    worker.submit(src, job, [&](Result) { ++delivered; });
    CHECK(entered.tryAcquire(1, 4000));
    worker.cancel();
    release.release();
    bool errorDelivered = false;
    worker.submit(
        src, [](const cv::Mat &) -> Result { throw std::runtime_error("expected"); },
        [&](Result r) { errorDelivered = r.error == Error::Execution && r.image.empty(); });
    until([&] { return errorDelivered; });
    CHECK(delivered == 1);
    std::atomic<bool> completed{false};
    {
        Worker closing;
        closing.submit(
            src,
            [&](const cv::Mat &snapshot) {
                entered.release();
                QThread::msleep(60);
                completed = true;
                return process(snapshot, {Operation::Blur});
            },
            [&](Result) { ++delivered; });
        CHECK(entered.tryAcquire(1, 4000));
    }
    CHECK(completed && delivered == 1);
}
static void plugins(const QString &fixture, const QString &dir, const QString &marker) {
    auto files = discover(dir);
    CHECK(files.size() >= 4);
    cv::Mat src(9, 7, CV_8UC3, cv::Scalar(240, 20, 5));
    qputenv("IMAGING_TEST_MARKER", marker.toUtf8());
    Request r{Operation::Vmf, Backend::Cpu};
    for (const auto &f : files) {
        if (f.iid == INSTRUMENT_IID) {
            auto result = runInstrument(f.path, f.iid, src, {Operation::Custom});
            CHECK(result && result.request.instrument == "impulse_noise" &&
                  result.image.size() == src.size());
            continue;
        }
        r.operation = f.iid == FILTER_IID  ? Operation::Vmf
                      : f.iid == COLOR_IID ? Operation::Clahe
                                           : Operation::Noise;
        auto got = runInstrument(f.path, f.iid, src, r);
        CHECK(got && equal(got.image, process(src, r).image));
    }
    CHECK(runInstrument({}, COLOR_IID, src, r).error == Error::Execution);
    CHECK(runInstrument(fixture, FILTER_IID, src, r).error == Error::Execution);
    qputenv("IMAGING_TEST_VERSION", "0");
    CHECK(runInstrument(fixture, INSTRUMENT_IID, src, r).error == Error::Execution);
    qunsetenv("IMAGING_TEST_VERSION");
    auto ok = runInstrument(fixture, INSTRUMENT_IID, src, r);
    CHECK(ok && equal(ok.image, src) && ok.image.data != src.data);
    CHECK(ok.request.operation == Operation::Custom && ok.request.instrument == "Test instrument");
    CHECK(runInstrument(fixture, INSTRUMENT_IID, src, {Operation::Custom, Backend::Cuda}).error ==
          Error::UnsupportedBackend);
    CHECK(runInstrument(fixture, INSTRUMENT_IID, cv::Mat(1, 1, CV_8U), r).error == Error::InvalidInput);
    qputenv("IMAGING_TEST_THROW", "1");
    CHECK(runInstrument(fixture, INSTRUMENT_IID, src, r).error == Error::Execution);
    qunsetenv("IMAGING_TEST_THROW");
    QString busy = marker + ".busy";
    qputenv("IMAGING_TEST_BUSY", busy.toUtf8());
    bool published = false;
    {
        Worker closing;
        closing.submit(
            src,
            [fixture, r](const cv::Mat &snapshot) {
                return runInstrument(fixture, INSTRUMENT_IID, snapshot, r);
            },
            [&](Result) { published = true; });
        until([&] { return QFileInfo::exists(busy); });
    }
    qunsetenv("IMAGING_TEST_BUSY");
    CHECK(!published && !QFileInfo::exists(busy));
    QFile log(marker);
    CHECK(log.open(QIODevice::ReadOnly) && log.readAll().count("unloaded") == 6);
}
static void drop(QWidget *view, QMimeData &mime) {
    QDragEnterEvent enter(QPoint(2, 2), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(view, &enter);
    CHECK(enter.isAccepted());
    QDropEvent event({2, 2}, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(view, &event);
    CHECK(event.isAccepted());
}
static void controllerTests(const QString &runner, const QString &dir) {
    ImagingInstrumentsController controller;
    QImage patch(31, 29, QImage::Format_RGB888);
    patch.fill(QColor(202, 21, 9));
    patch.setPixelColor(15, 14, Qt::white);
    QString input = dir + "/input.png", output = dir + "/output.png";
    CHECK(patch.save(input));
    cv::Mat wide(1, 3, CV_16U);
    wide.at<ushort>(0, 0) = 0;
    wide.at<ushort>(0, 1) = 32768;
    wide.at<ushort>(0, 2) = 65535;
    auto widePath = dir + "/wide.png";
    CHECK(cv::imwrite(widePath.toStdString(), wide));
    controller.loadImage(widePath);
    CHECK(controller.currentImage().type() == CV_8UC1 && controller.currentImage().ptr()[1] == 128);
    CHECK(QProcess::execute(runner, {"threshold", "cpu", widePath, output}) == 0);
    CHECK(equal(process(controller.currentImage(), {Operation::Threshold}).image,
                cv::imread(output.toStdString(), cv::IMREAD_UNCHANGED)));
    controller.loadImage(input);
    auto original = controller.currentImage().clone();
    CHECK(original.at<cv::Vec3b>(0, 0) == cv::Vec3b(9, 21, 202));
    controller.switchToDragDropView();
    QMimeData url;
    url.setUrls({QUrl::fromLocalFile(input)});
    drop(controller.main_window, url);
    CHECK(equal(controller.currentImage(), original));
    QMimeData raw;
    raw.setImageData(patch);
    drop(controller.image_view, raw);
    CHECK(equal(controller.currentImage(), original));
    int done = 0;
    bool success = false;
    QObject::connect(&controller, &ImagingInstrumentsController::processingFinished, [&](bool ok) {
        success = ok;
        ++done;
    });
    bool triggered = false;
    QTimer::singleShot(0, [&] {
        if (auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget())) {
            for (auto *action : menu->actions()) {
                if (action->text() == "Filter") {
                    action->trigger();
                    triggered = true;
                    break;
                }
            }
            menu->close();
        }
    });
    QContextMenuEvent context(QContextMenuEvent::Mouse, QPoint(2, 2),
                              controller.image_view->mapToGlobal(QPoint(2, 2)));
    QApplication::sendEvent(controller.image_view, &context);
    CHECK(triggered);
    until([&] { return done == 1; });
    CHECK(success && QProcess::execute(runner, {"vmf_l1_3x3", "auto", input, output}) == 0);
    CHECK(equal(controller.currentImage(), cv::imread(output.toStdString())));
    controller.applyBinarization();
    until([&] { return done == 2; });
    CHECK(success && controller.currentImage().type() == CV_8UC1);
    auto last = controller.currentImage().clone();
    controller.applyVectorFilter();
    until([&] { return done == 3; });
    CHECK(!success && equal(last, controller.currentImage()));
    controller.resetImage();
    CHECK(equal(original, controller.currentImage()));
    controller.applyDeBlur();
    QImage replacement(5, 3, QImage::Format_Grayscale8);
    replacement.fill(33);
    controller.onImageDropped(replacement);
    controller.applyBlur();
    until([&] { return done >= 4; });
    CHECK(done == 4 && equal(importImage(replacement), controller.currentImage()));
    controller.onImageDropped(patch);
    controller.enterImpulseNoiseMode();
    controller.noise_density = 1;
    controller.applyImpulseNoise();
    until([&] { return done == 5; });
    CHECK(success && !equal(original, controller.currentImage()));
    controller.noise_density = 0;
    controller.applyImpulseNoise();
    until([&] { return done == 6; });
    CHECK(success && equal(original, controller.currentImage()));
    controller.exitImpulseNoiseMode();
    controller.applyDeBlur();
    controller.image_view->close();
}
int main(int argc, char **argv) try {
    QApplication app(argc, argv);
    CHECK(argc == 4);
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    formats();
    workerTests();
    plugins(argv[2], argv[3], tmp.path() + "/lifetime");
    controllerTests(argv[1], tmp.path());
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
