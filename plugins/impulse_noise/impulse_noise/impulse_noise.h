#pragma once
#include "plugin_interface.h"

class Impulse_noise final : public QObject, public PluginInstrument {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID INSTRUMENT_IID FILE "instrument.json")
    Q_INTERFACES(PluginInstrument)
  public:
    QString context_menu_str() const override { return tr("Salt and Pepper"); }
    QString plugin_name() const override { return "impulse_noise"; }
    QString plugin_version() const override { return "1.0"; }
    QString compatible_app_version() const override { return "1"; }
    bool supports(int type) const override { return type == CV_8UC3; }
    imaging::Backend backend() const override { return imaging::Backend::Cpu; }
    QMap<QString, QVariant> defaultParameters() const override { return {}; }
    void processImage(const cv::Mat &input, cv::Mat &output, const QMap<QString, QVariant> &) override;
};
