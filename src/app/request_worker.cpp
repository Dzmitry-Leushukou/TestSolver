#include "app/request_worker.hpp"

#include <utility>

namespace ts {

RequestWorker::RequestWorker(Job job)
    : job_(std::move(job)), thread_([this] { loop(); }) {}

RequestWorker::~RequestWorker() {
    {
        const std::scoped_lock lock(mutex_);
        stopping_ = true;
        latestTicket_.fetch_add(1);  // makes the running job's token report cancellation
    }
    wakeUp_.notify_one();
    thread_.join();
}

void RequestWorker::trigger() {
    {
        const std::scoped_lock lock(mutex_);
        latestTicket_.fetch_add(1);
    }
    wakeUp_.notify_one();
}

void RequestWorker::loop() {
    while (true) {
        std::uint64_t ticket = 0;
        {
            std::unique_lock lock(mutex_);
            wakeUp_.wait(lock, [this] { return stopping_ || latestTicket_ != startedTicket_; });
            if (stopping_) {
                return;
            }
            ticket = latestTicket_;
            startedTicket_ = ticket;
        }
        job_(CancellationToken(latestTicket_, ticket));
    }
}

}  // namespace ts
