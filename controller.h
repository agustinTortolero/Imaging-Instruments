#pragma once
#include "image_view.h"
#include "mainwindow.h"
#include "qt/worker.h"
#include "qt/instruments.h"
#include <QMenu>

enum MessageType { ERROR_MSG, STATUS_MSG };

class ImagingInstrumentsController : public QObject {
    Q_OBJECT
  public:
    explicit ImagingInstrumentsController(QObject *parent = nullptr);
    ~ImagingInstrumentsController() override;
    ImageView *image_view;
    ImagingInstrumentsView *main_window;
    float noise_density = 0;
    void loadImage(const QString &fileName);
    void onImageDropped(const QImage &image);
    void switchToDragDropView();
    void resetImage();
    void cancel();
    const cv::Mat &currentImage() const { return current; }
    void logMessage(const QString &message, MessageType type);
    QString getTheme() const { return currentTheme; }
    void setTheme(const QString &theme);
    void enterImpulseNoiseMode();
    void exitImpulseNoiseMode();
    bool isImpulseNoiseMode() const { return noiseMode; }
    bool isDrawingMode() const { return drawingMode; }
    void enterDrawingMode();
    void exitDrawingMode();
    void applyImpulseNoise();
    void applyVectorFilter();
    void applyColorEnhancement();
    void applyEqualization();
    void applySobelFilter();
    void applyBlur();
    void applyDeBlur();
    void applyBinarization(int threshold = 128);
    void applyErosion(int radius = 3);
    void applyDilation(int radius = 3);
    void applyOpening(int radius = 3);
    void applyClosing(int radius = 3);
    void addCustomInstrumentActions(QMenu *menu);
  signals:
    void themeChanged(const QString &theme);
    void processingFinished(bool success);

  private:
    cv::Mat original, current, noiseBase;
    QString currentTheme = "Cyberpunk";
    bool noiseMode = false;
    bool drawingMode = false;
    imaging::Worker worker;
    void submit(imaging::Request request, const QString &iid = {}, const QString &path = {});
    void morphology(imaging::Operation operation, int radius);
    QString instrumentDirectory() const;
    void replaceImage(cv::Mat input);
};
