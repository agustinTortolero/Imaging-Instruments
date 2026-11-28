#include "plugin_interface.h"
using namespace imaging;

class ColorEnhancement final : public QObject, public PluginInterfaceColorEnhancement {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID COLOR_IID)
    Q_INTERFACES(PluginInterfaceColorEnhancement)
  public:
    bool supports(Operation op, int type) const override {
        return (op == Operation::Equalize || op == Operation::Clahe) &&
               (type == CV_8UC1 || type == CV_8UC3);
    }
    Result run(const cv::Mat &input, const Request &request) override { return process(input, request); }
};
#include "color.moc"
