#pragma once

#include "common/cancellation_token.hpp"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>

namespace ts {

// Runs jobs on a background thread with "latest request wins" semantics.
//
// submit() never blocks. If a job is already running it is told to cancel
// (through its CancellationToken), and the new job starts once it returns.
// Several submits in a row collapse into one run of the last job.
class RequestWorker {
public:
    // Must not throw: report errors inside the job.
    using Job = std::function<void(const CancellationToken&)>;

    RequestWorker();
    ~RequestWorker();  // cancels the running job and waits for it

    RequestWorker(const RequestWorker&) = delete;
    RequestWorker& operator=(const RequestWorker&) = delete;

    void submit(Job job);

private:
    void loop();

    Job pendingJob_;  // guarded by mutex_
    std::atomic<std::uint64_t> latestTicket_{0};  // bumped by every trigger()
    std::uint64_t startedTicket_ = 0;             // touched only by the worker thread
    bool stopping_ = false;

    std::mutex mutex_;
    std::condition_variable wakeUp_;
    std::thread thread_;  // declared last: starts after all other members exist
};

}  // namespace ts
