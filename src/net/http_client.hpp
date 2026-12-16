#pragma once

#include "common/cancellation_token.hpp"

#include <string>
#include <vector>

namespace ts {

struct HttpResponse {
    long status = 0;
    std::string body;
};

// Minimal blocking HTTP(S) client on top of libcurl.
// Each call uses its own connection, so one instance is safe to share.
class HttpClient {
public:
    HttpClient();

    // Sends `body` as application/json. There is no timeout: the request runs
    // until it completes or `cancel` reports cancellation.
    //
    // Throws OperationCancelled if cancelled, std::runtime_error on network
    // errors. HTTP error statuses (4xx/5xx) are returned, not thrown.
    HttpResponse postJson(const std::string& url, const std::string& body,
                          const std::vector<std::string>& extraHeaders,
                          const CancellationToken& cancel) const;
};

}  // namespace ts
