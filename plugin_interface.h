#pragma once
#include "processing.h"
#include <QObject>
#include <QVariant>

#define NOISE_IID "org.imaginginstruments.Noise/1.0"
#define COLOR_IID "org.imaginginstruments.ColorEnhancement/1.0"
#define FILTER_IID "org.imaginginstruments.Filtering/1.0"
#define INSTRUMENT_IID "org.imaginginstruments.Instrument/1.0"

class BuiltinInstrument {
  public:
    virtual ~BuiltinInstrument() = default;
    virtual bool supports(imaging::Operation operation, int cvType) const = 0;
    virtual imaging::Result run(const cv::Mat &input, const imaging::Request &request) = 0;
};
class PluginInterfaceNoise : public BuiltinInstrument {};
class PluginInterfaceFiltering : public BuiltinInstrument {};
class PluginInterfaceColorEnhancement : public BuiltinInstrument {};

class PluginInstrument {
  public:
    virtual ~PluginInstrument() = default;
    virtual bool supports(int cvType) const = 0;
    virtual imaging::Backend backend() const = 0;
    virtual void processImage(const cv::Mat &input, cv::Mat &output,
                              const QMap<QString, QVariant> &parameters) = 0;
    virtual QString context_menu_str() const = 0;
    virtual QString plugin_name() const = 0;
    virtual QString plugin_version() const = 0;
    virtual QString compatible_app_version() const = 0;
    virtual QMap<QString, QVariant> defaultParameters() const = 0;
};
Q_DECLARE_INTERFACE(PluginInterfaceNoise, NOISE_IID)
Q_DECLARE_INTERFACE(PluginInterfaceColorEnhancement, COLOR_IID)
Q_DECLARE_INTERFACE(PluginInterfaceFiltering, FILTER_IID)
Q_DECLARE_INTERFACE(PluginInstrument, INSTRUMENT_IID)
