#include "plugin_interface.h"
#include <QFile>
#include <QThread>
class TestInstrument : public QObject, public PluginInstrument {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID INSTRUMENT_IID)
    Q_INTERFACES(PluginInstrument)
  public:
    ~TestInstrument() {
        QFile marker(qEnvironmentVariable("IMAGING_TEST_MARKER"));
        if (marker.open(QIODevice::Append))
            marker.write("unloaded\n");
    }
    imaging::Backend backend() const override { return imaging::Backend::Cpu; }
    bool supports(int type) const override { return type == CV_8UC3; }
    void processImage(const cv::Mat &input, cv::Mat &out, const QMap<QString, QVariant> &) override {
        if (qEnvironmentVariableIsSet("IMAGING_TEST_THROW"))
            throw std::runtime_error("instrument failure");
        const auto busy = qEnvironmentVariable("IMAGING_TEST_BUSY");
        if (!busy.isEmpty()) {
            QFile flag(busy);
            if (!flag.open(QIODevice::WriteOnly))
                throw std::runtime_error("cannot create activity marker");
            flag.close();
            QThread::msleep(100);
            QFile::remove(busy);
        }
        out = input;
    }
    QString compatible_app_version() const override {
        return qEnvironmentVariable("IMAGING_TEST_VERSION", "1");
    }
    QString context_menu_str() const override { return "Test"; }
    QString plugin_name() const override { return "Test instrument"; }
    QString plugin_version() const override { return "1.0"; }
    QMap<QString, QVariant> defaultParameters() const override { return {}; }
};
#include "test_instrument.moc"
