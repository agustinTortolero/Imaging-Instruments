#include "plugin_interface.h"
using namespace imaging;

class VectorFiltering final : public QObject, public PluginInterfaceFiltering {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID FILTER_IID)
    Q_INTERFACES(PluginInterfaceFiltering)
  public:
    bool supports(Operation op, int type) const override {
        return (op == Operation::Vmf || op == Operation::MeanThree) && type == CV_8UC3;
    }
    Result run(const cv::Mat &input, const Request &request) override { return process(input, request); }
};
#include "filter.moc"
