#include "instruments.h"
#include "plugin_interface.h"
#include <QDir>
#include <QPluginLoader>
#include <QJsonObject>
#include <QDebug>
#include <QScopeGuard>

namespace imaging {
QList<InstrumentFile> discover(const QString &directory) {
    QList<InstrumentFile> files;
    QDir dir(directory);
    for (const auto &file : dir.entryInfoList(QDir::Files)) {
        if (!QLibrary::isLibrary(file.fileName()))
            continue;
        QPluginLoader loader(file.absoluteFilePath());
        const auto meta = loader.metaData();
        auto iid = meta.value("IID").toString();
        if (iid != NOISE_IID && iid != FILTER_IID && iid != COLOR_IID && iid != INSTRUMENT_IID) {
            qWarning() << file.fileName() << "unsupported instrument IID" << iid;
            continue;
        }
        auto label = meta.value("MetaData")
                         .toObject()
                         .value("label")
                         .toString(meta.value("className").toString());
        files.append({file.absoluteFilePath(), iid, label});
    }
    return files;
}
Result runInstrument(const QString &path, const QString &expected, const cv::Mat &input,
                     const Request &r) {
    auto fail = [&](QString message) { return Result{r, {}, Error::Execution, message.toStdString()}; };
    if (!validImage(input))
        return {r, {}, Error::InvalidInput, "Expected Gray8 or BGR8"};
    if (path.isEmpty() || !QFileInfo::exists(path))
        return fail("Missing instrument: " + expected);
    QPluginLoader loader(path);
    loader.setLoadHints({});
    if (loader.metaData().value("IID").toString() != expected)
        return fail("Incompatible instrument IID: " + path);
    QObject *object = loader.instance();
    if (!object)
        return fail(loader.errorString());
    auto release = qScopeGuard([&loader] { loader.unload(); });
    // Destroy plugin-owned temporaries and detach output before the loader goes out of scope.
    try {
        Result result{r};
        if (expected == INSTRUMENT_IID) {
            auto *plugin = qobject_cast<PluginInstrument *>(object);
            if (!plugin || plugin->compatible_app_version() != "1")
                return fail("Incompatible application version");
            if (!plugin->supports(input.type()))
                return {r, {}, Error::InvalidInput, "Unsupported instrument format"};
            const auto actual = plugin->backend();
            if ((actual != Backend::Cpu && actual != Backend::Cuda) ||
                (r.backend != Backend::Auto && r.backend != actual))
                return {r, {}, Error::UnsupportedBackend, "Unsupported custom instrument backend"};
            result.request.operation = Operation::Custom;
            result.request.instrument = plugin->plugin_name().toStdString();
            cv::Mat output;
            plugin->processImage(input, output, plugin->defaultParameters());
            result.actual = actual;
            result.image = std::move(output);
        } else {
            BuiltinInstrument *plugin = nullptr;
            if (expected == NOISE_IID)
                plugin = qobject_cast<PluginInterfaceNoise *>(object);
            if (expected == FILTER_IID)
                plugin = qobject_cast<PluginInterfaceFiltering *>(object);
            if (expected == COLOR_IID)
                plugin = qobject_cast<PluginInterfaceColorEnhancement *>(object);
            if (!plugin)
                return fail("Wrong instrument interface");
            if (!plugin->supports(r.operation, input.type()))
                return {r, {}, Error::InvalidInput, "Unsupported instrument operation or format"};
            result = plugin->run(input, r);
        }
        if (result.error != Error::None)
            return {r, result.actual, result.error, result.message};
        if (!validImage(result.image) || result.image.size() != input.size())
            return fail("Invalid instrument output");
        result.image = result.image.clone();
        return result;
    } catch (const std::exception &e) {
        return fail(QString::fromUtf8(e.what()));
    } catch (...) {
        return fail("Instrument threw an unknown exception");
    }
}
} // namespace imaging
