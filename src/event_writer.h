#pragma once
#include <QImage>
#include <QVariantMap>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

struct EventSample {
    QImage preview;
    QVariantMap metadata;
    int frame=0;
    double percent=0;
};

struct EventProgress {
    std::atomic_int pending{0}, saved{0}, failed{0};
};

class EventWriter {
public:
    ~EventWriter();
    bool enqueue(EventSample sample,const std::shared_ptr<EventProgress>& progress);
private:
    void run();
    std::mutex mutex;
    std::condition_variable ready;
    struct Job {
        EventSample sample;
        std::shared_ptr<EventProgress> progress;
    };
    std::deque<Job> queue;
    qsizetype retainedBytes=0;
    size_t outstanding=0;
    bool closing=false;
    std::jthread thread;
};

std::vector<bool> recordEvents(const std::vector<EventSample>& events);
