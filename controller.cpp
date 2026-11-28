#include "controller.h"
#include "qt/images.h"
#include "image_io.h"
#include "plugin_interface.h"
#include <QCoreApplication>
#include <QRandomGenerator>
#include <QStatusBar>

using namespace imaging;
ImagingInstrumentsController::ImagingInstrumentsController(QObject *parent)
    : QObject(parent), image_view(new ImageView), main_window(new ImagingInstrumentsView) {
    main_window->setController(this);
    image_view->setController(this);
    connect(image_view, &ImageView::imageDropped, this, &ImagingInstrumentsController::onImageDropped);
    connect(image_view, &ImageView::impulseNoiseRequested, this,
            &ImagingInstrumentsController::applyImpulseNoise);
    connect(this, &ImagingInstrumentsController::themeChanged, image_view, &ImageView::applyTheme);
    main_window->applyTheme(currentTheme);
    main_window->show();
}
ImagingInstrumentsController::~ImagingInstrumentsController() {
    cancel();
    delete image_view;
    delete main_window;
}
void ImagingInstrumentsController::cancel() { worker.cancel(); }
void ImagingInstrumentsController::switchToDragDropView() {
    cancel();
    current.release();
    original.release();
    noiseBase.release();
    noiseMode = drawingMode = false;
    image_view->clearImage();
    main_window->show();
    image_view->hide();
}
void ImagingInstrumentsController::loadImage(const QString &path) try {
    auto input = readImage(std::filesystem::path(path.toStdU16String()));
    if (input.empty()) {
        // Preserve Qt-only image codecs such as XPM on OpenCV builds without them.
        onImageDropped(QImage(path));
        return;
    }
    replaceImage(std::move(input));
} catch (const std::exception &e) {
    logMessage(QString::fromUtf8(e.what()), ERROR_MSG);
}
void ImagingInstrumentsController::onImageDropped(const QImage &image) try {
    replaceImage(importImage(image));
} catch (const std::exception &e) {
    logMessage(QString::fromUtf8(e.what()), ERROR_MSG);
}
void ImagingInstrumentsController::replaceImage(cv::Mat input) {
    if (input.empty()) {
        logMessage(tr("Unable to load image"), ERROR_MSG);
        return;
    }
    auto pixels = imaging::displayImage(input);
    if (pixels.isNull()) {
        logMessage(tr("Unable to display image"), ERROR_MSG);
        return;
    }
    auto snapshot = input.clone();
    cancel();
    current = std::move(input);
    original = std::move(snapshot);
    noiseBase.release();
    noiseMode = drawingMode = false;
    image_view->clearImage();
    image_view->applyTheme(currentTheme);
    image_view->displayImage(pixels);
    image_view->show();
    main_window->hide();
}
void ImagingInstrumentsController::resetImage() try {
    if (original.empty())
        return;
    auto restored = original.clone();
    auto pixels = imaging::displayImage(restored);
    if (pixels.isNull()) {
        logMessage(tr("Cannot display original image"), ERROR_MSG);
        return;
    }
    cancel();
    current = std::move(restored);
    image_view->displayImage(pixels);
} catch (const std::exception &e) {
    logMessage(QString::fromUtf8(e.what()), ERROR_MSG);
}
void ImagingInstrumentsController::logMessage(const QString &msg, MessageType type) {
    if (type == ERROR_MSG) {
        qWarning().noquote() << msg;
        auto *view = image_view->isVisible() ? static_cast<QMainWindow *>(image_view) : main_window;
        view->statusBar()->showMessage(msg);
    } else {
        qDebug().noquote() << msg;
    }
}
void ImagingInstrumentsController::setTheme(const QString &theme) {
    currentTheme = theme;
    emit themeChanged(theme);
}
QString ImagingInstrumentsController::instrumentDirectory() const {
    return qEnvironmentVariable("IMAGING_INSTRUMENT_PATH",
                                QCoreApplication::applicationDirPath() + "/" IMAGING_INSTRUMENT_DIR);
}
void ImagingInstrumentsController::submit(Request request, const QString &iid, const QString &chosen) {
    QString path = chosen;
    if (!iid.isEmpty() && path.isEmpty()) {
        for (const auto &file : discover(instrumentDirectory()))
            if (file.iid == iid) {
                path = file.path;
                break;
            }
    }
    const cv::Mat &source = request.operation == Operation::Noise && noiseMode ? noiseBase : current;
    worker.submit(
        source,
        [request, iid, path](const cv::Mat &snapshot) {
            return iid.isEmpty() ? process(snapshot, request)
                                 : runInstrument(path, iid, snapshot, request);
        },
        [this](Result result) {
            QImage pixels;
            if (result)
                pixels = imaging::displayImage(result.image);
            if (pixels.isNull()) {
                logMessage(result.message.empty() ? tr("Cannot display instrument output")
                                                  : QString::fromStdString(result.message),
                           ERROR_MSG);
                emit processingFinished(false);
                return;
            }
            current = std::move(result.image);
            image_view->displayImage(pixels);
            image_view->statusBar()->showMessage(result.actual == Backend::Cuda ? tr("CUDA") : tr("CPU"),
                                                 2000);
            emit processingFinished(true);
        });
}
void ImagingInstrumentsController::addCustomInstrumentActions(QMenu *menu) {
    for (const auto &file : discover(instrumentDirectory())) {
        if (file.iid == INSTRUMENT_IID)
            menu->addAction(file.label, this,
                            [this, file] { submit({Operation::Custom}, file.iid, file.path); });
    }
    if (menu->isEmpty())
        menu->addAction(tr("No Custom Instruments"))->setEnabled(false);
}
void ImagingInstrumentsController::enterImpulseNoiseMode() {
    cancel();
    // Every publication replaces current with owned storage. Keep the old pixels alive for previews.
    noiseBase = current;
    noiseMode = true;
}
void ImagingInstrumentsController::exitImpulseNoiseMode() {
    noiseMode = false;
    noiseBase.release();
}
void ImagingInstrumentsController::enterDrawingMode() {
    cancel();
    drawingMode = true;
    image_view->setDragging(false);
}
void ImagingInstrumentsController::exitDrawingMode() {
    drawingMode = false;
    image_view->setDragging(true);
}
void ImagingInstrumentsController::applyImpulseNoise() {
    if (!noiseMode)
        return;
    Request r{Operation::Noise, Backend::Cpu};
    r.density = noise_density;
    r.seed = QRandomGenerator::global()->generate();
    submit(r, NOISE_IID);
}
void ImagingInstrumentsController::applyVectorFilter() { submit({Operation::Vmf}, FILTER_IID); }
void ImagingInstrumentsController::applyColorEnhancement() { submit({Operation::Clahe}, COLOR_IID); }
void ImagingInstrumentsController::applyEqualization() { submit({Operation::Equalize}, COLOR_IID); }
void ImagingInstrumentsController::applySobelFilter() { submit({Operation::Sobel}); }
void ImagingInstrumentsController::applyBlur() { submit({Operation::Blur}); }
void ImagingInstrumentsController::applyDeBlur() { submit({Operation::Deblur}); }
void ImagingInstrumentsController::applyBinarization(int threshold) {
    Request r{Operation::Threshold};
    r.threshold = threshold;
    submit(r);
}
void ImagingInstrumentsController::morphology(Operation op, int radius) {
    Request r{op};
    r.radius = radius;
    submit(r);
}
void ImagingInstrumentsController::applyErosion(int r) { morphology(Operation::Erode, r); }
void ImagingInstrumentsController::applyDilation(int r) { morphology(Operation::Dilate, r); }
void ImagingInstrumentsController::applyOpening(int r) { morphology(Operation::Open, r); }
void ImagingInstrumentsController::applyClosing(int r) { morphology(Operation::Close, r); }
