#include "event_writer.h"
#include "studio.h"
#include <algorithm>

namespace {
constexpr size_t maxOutstanding=256;
constexpr qsizetype maxPreviewBytes=64*1024*1024;
constexpr size_t batchSize=32;
}

EventWriter::~EventWriter() {
    {
        std::lock_guard guard(mutex);
        closing=true;
    }
    ready.notify_one();
    if(thread.joinable())thread.join();
}

bool EventWriter::enqueue(EventSample sample,const std::shared_ptr<EventProgress>& progress) {
    const auto bytes=sample.preview.sizeInBytes();
    {
        std::lock_guard guard(mutex);
        if(closing || outstanding>=maxOutstanding || bytes>maxPreviewBytes-retainedBytes){
            ++progress->failed;
            return false;
        }
        if(!thread.joinable())thread=std::jthread([this]{run();});
        queue.push_back({std::move(sample),progress});
        ++progress->pending;
        retainedBytes+=bytes;
        ++outstanding;
    }
    ready.notify_one();
    return true;
}

void EventWriter::run() {
    for(;;){
        std::vector<EventSample> samples;
        std::vector<std::shared_ptr<EventProgress>> sessions;
        qsizetype bytes=0;
        {
            std::unique_lock guard(mutex);
            ready.wait(guard,[this]{return closing || !queue.empty();});
            if(queue.empty())break;
            const auto count=std::min(queue.size(),batchSize);
            samples.reserve(count);
            sessions.reserve(count);
            for(size_t i=0;i<count;++i){
                bytes+=queue.front().sample.preview.sizeInBytes();
                samples.push_back(std::move(queue.front().sample));
                sessions.push_back(std::move(queue.front().progress));
                queue.pop_front();
            }
        }
        const auto results=recordEvents(samples);
        samples.clear();
        {
            std::lock_guard guard(mutex);
            retainedBytes-=bytes;
            outstanding-=sessions.size();
        }
        for(size_t i=0;i<sessions.size();++i){
            if(results[i])++sessions[i]->saved;
            else ++sessions[i]->failed;
            --sessions[i]->pending;
        }
    }
    releaseDatabase();
}
