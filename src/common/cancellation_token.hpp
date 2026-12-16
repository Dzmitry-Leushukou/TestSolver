#pragma once

#include <atomic>
#include <cstdint>
#include <stdexcept>

namespace ts {

// Thrown when an operation stops because a newer request superseded it.
class OperationCancelled : public std::runtime_error {
public:
    OperationCancelled() : std::runtime_error("operation cancelled") {}
};

// Lets a long-running job find out that it is no longer wanted.
//
// Every request gets a ticket number. The token watches the counter of the
// latest issued ticket: once a newer ticket exists, this request is stale.
class CancellationToken {
public:
    CancellationToken(const std::atomic<std::uint64_t>& latestTicket, std::uint64_t ownTicket)
        : latestTicket_(latestTicket), ownTicket_(ownTicket) {}

    [[nodiscard]] bool isCancelled() const {
        return latestTicket_.load(std::memory_order_acquire) != ownTicket_;
    }

    void throwIfCancelled() const {
        if (isCancelled()) {
            throw OperationCancelled{};
        }
    }

private:
    const std::atomic<std::uint64_t>& latestTicket_;
    std::uint64_t ownTicket_;
};

}  // namespace ts
