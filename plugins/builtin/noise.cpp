#include "plugin_interface.h"
using namespace imaging;

class ImpulseNoise final : public QObject, public PluginInterfaceNoise {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID NOISE_IID)
    Q_INTERFACES(PluginInterfaceNoise)
  public:
    bool supports(Operation op, int type) const override {
        return op == Operation::Noise && (type == CV_8UC1 || type == CV_8UC3);
    }
    Result run(const cv::Mat &input, const Request &request) override { return process(input, request); }
};
#include "noise.moc"
