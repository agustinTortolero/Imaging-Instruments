#include "worker.h"
#include <QtConcurrent/QtConcurrentRun>
namespace imaging {
Worker::Worker(QObject *parent) : QObject(parent) {
    pool.setMaxThreadCount(1);
    connect(&watcher, &QFutureWatcher<Result>::finished, this, [this] {
        auto result = watcher.result();
        auto deliver = std::move(complete);
        bool current = active == generation;
        active = 0;
        if (pending) {
            auto next = std::move(*pending);
            pending.reset();
            start(std::move(next));
        }
        if (current)
            deliver(std::move(result));
    });
}
void Worker::cancel() {
    ++generation;
    pending.reset();
}
Worker::~Worker() {
    cancel();
    disconnect(&watcher, nullptr, this, nullptr);
    pool.waitForDone();
}
void Worker::submit(const cv::Mat &image, Job job, Completion done) {
    const auto id = ++generation;
    cv::Mat snapshot;
    try {
        snapshot = image.clone();
    } catch (const std::exception &e) {
        pending.reset();
        Result error{{}, {}, Error::Execution, e.what()};
        QMetaObject::invokeMethod(
            this,
            [this, id, done = std::move(done), error = std::move(error)] {
                if (generation == id)
                    done(error);
            },
            Qt::QueuedConnection);
        return;
    }
    Pending task{id, std::move(snapshot), std::move(job), std::move(done)};
    if (active)
        pending = std::move(task);
    else
        start(std::move(task));
}
void Worker::start(Pending task) {
    active = task.id;
    complete = std::move(task.done);
    watcher.setFuture(
        QtConcurrent::run(&pool, [input = std::move(task.input), job = std::move(task.job)] {
            try {
                return job(input);
            } catch (const std::exception &e) {
                return Result{{}, {}, Error::Execution, e.what()};
            } catch (...) {
                return Result{{}, {}, Error::Execution, "Instrument execution failed"};
            }
        }));
}
} // namespace imaging
