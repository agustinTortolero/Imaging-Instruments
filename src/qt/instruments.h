#pragma once
#include "processing.h"
#include <QString>
#include <QList>
namespace imaging {
struct InstrumentFile {
    QString path, iid, label;
};
QList<InstrumentFile> discover(const QString &directory);
Result runInstrument(const QString &path, const QString &expectedIid, const cv::Mat &input,
                     const Request &request);
} // namespace imaging
