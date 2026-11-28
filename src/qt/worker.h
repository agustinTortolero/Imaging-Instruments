#pragma once
#include "processing.h"
#include <QFutureWatcher>
#include <QThreadPool>
#include <functional>
#include <optional>

namespace imaging {
// All public methods run on the owning (GUI) thread.
class Worker : public QObject {
  public:
    using Job = std::function<Result(const cv::Mat &)>;
    using Completion = std::function<void(Result)>;
    explicit Worker(QObject *parent = nullptr);
    ~Worker() override;
    void submit(const cv::Mat &image, Job job, Completion done);
    void cancel();

  private:
    struct Pending {
        quint64 id;
        cv::Mat input;
        Job job;
        Completion done;
    };
    void start(Pending task);
    QThreadPool pool;
    QFutureWatcher<Result> watcher;
    std::optional<Pending> pending;
    Completion complete;
    quint64 generation = 0;
    quint64 active = 0;
};
} // namespace imaging
