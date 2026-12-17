#include "app/request_worker.hpp"

#include <utility>

namespace ts {

RequestWorker::RequestWorker() : thread_([this] { loop(); }) {}

RequestWorker::~RequestWorker() {
    {
        const std::scoped_lock lock(mutex_);
        stopping_ = true;
        latestTicket_.fetch_add(1);  // makes the running job's token report cancellation
    }
    wakeUp_.notify_one();
    thread_.join();
}

void RequestWorker::submit(Job job) {
    {
        const std::scoped_lock lock(mutex_);
        pendingJob_ = std::move(job);
        latestTicket_.fetch_add(1);
    }
    wakeUp_.notify_one();
}

void RequestWorker::loop() {
    while (true) {
        std::uint64_t ticket = 0;
        Job job;
        {
            std::unique_lock lock(mutex_);
            wakeUp_.wait(lock, [this] { return stopping_ || latestTicket_ != startedTicket_; });
            if (stopping_) {
                return;
            }
            ticket = latestTicket_;
            startedTicket_ = ticket;
            job = std::move(pendingJob_);
        }
        job(CancellationToken(latestTicket_, ticket));
    }
}

}  // namespace ts
