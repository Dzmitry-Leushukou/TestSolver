#pragma once

#include "common/cancellation_token.hpp"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>

namespace th {

// Runs a job on a background thread with "latest request wins" semantics.
//
// trigger() never blocks. If a job is already running it is told to cancel
// (through its CancellationToken) and the job is started again once it
// returns. Several triggers in a row collapse into a single new run.
class RequestWorker {
public:
    using Job = std::function<void(const CancellationToken&)>;

    // `job` must not throw: report errors inside it.
    explicit RequestWorker(Job job);
    ~RequestWorker();  // cancels the running job and waits for it

    RequestWorker(const RequestWorker&) = delete;
    RequestWorker& operator=(const RequestWorker&) = delete;

    void trigger();

private:
    void loop();

    Job job_;
    std::atomic<std::uint64_t> latestTicket_{0};  // bumped by every trigger()
    std::uint64_t startedTicket_ = 0;             // touched only by the worker thread
    bool stopping_ = false;

    std::mutex mutex_;
    std::condition_variable wakeUp_;
    std::thread thread_;  // declared last: starts after all other members exist
};

}  // namespace th
