#include "net/http_client.hpp"

#include <curl/curl.h>

#include <memory>
#include <stdexcept>

namespace th {
namespace {

// curl_global_init must run once per process before any other curl call.
class CurlGlobal {
public:
    CurlGlobal() {
        if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
            throw std::runtime_error("curl_global_init failed");
        }
    }
    ~CurlGlobal() { curl_global_cleanup(); }

    CurlGlobal(const CurlGlobal&) = delete;
    CurlGlobal& operator=(const CurlGlobal&) = delete;
};

struct EasyCleanup {
    void operator()(CURL* handle) const { curl_easy_cleanup(handle); }
};
struct HeaderListCleanup {
    void operator()(curl_slist* list) const { curl_slist_free_all(list); }
};

using EasyHandle = std::unique_ptr<CURL, EasyCleanup>;
using HeaderList = std::unique_ptr<curl_slist, HeaderListCleanup>;

std::size_t appendToString(char* data, std::size_t size, std::size_t count, void* target) {
    static_cast<std::string*>(target)->append(data, size * count);
    return size * count;
}

// libcurl polls this during the transfer (at least once a second).
// A non-zero return aborts the request with CURLE_ABORTED_BY_CALLBACK.
int abortIfCancelled(void* token, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
    return static_cast<const CancellationToken*>(token)->isCancelled() ? 1 : 0;
}

HeaderList buildHeaders(const std::vector<std::string>& extraHeaders) {
    curl_slist* list = curl_slist_append(nullptr, "Content-Type: application/json");
    for (const std::string& header : extraHeaders) {
        list = curl_slist_append(list, header.c_str());
    }
    return HeaderList(list);
}

}  // namespace

HttpClient::HttpClient() {
    static const CurlGlobal global;
}

HttpResponse HttpClient::postJson(const std::string& url, const std::string& body,
                                  const std::vector<std::string>& extraHeaders,
                                  const CancellationToken& cancel) const {
    const EasyHandle curl(curl_easy_init());
    if (!curl) {
        throw std::runtime_error("curl_easy_init failed");
    }

    const HeaderList headers = buildHeaders(extraHeaders);
    HttpResponse response;
    char errorText[CURL_ERROR_SIZE] = {};

    CURL* handle = curl.get();
    curl_easy_setopt(handle, CURLOPT_URL, url.c_str());
    curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers.get());
    curl_easy_setopt(handle, CURLOPT_POSTFIELDS, body.data());
    curl_easy_setopt(handle, CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(body.size()));
    curl_easy_setopt(handle, CURLOPT_USERAGENT, "test-helper/0.1");
    curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);  // required when used from threads
    curl_easy_setopt(handle, CURLOPT_ERRORBUFFER, errorText);

    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, &appendToString);
    curl_easy_setopt(handle, CURLOPT_WRITEDATA, &response.body);

    curl_easy_setopt(handle, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(handle, CURLOPT_XFERINFOFUNCTION, &abortIfCancelled);
    curl_easy_setopt(handle, CURLOPT_XFERINFODATA, &cancel);

    const CURLcode result = curl_easy_perform(handle);

    if (result == CURLE_ABORTED_BY_CALLBACK) {
        throw OperationCancelled{};
    }
    if (result != CURLE_OK) {
        const std::string details = errorText[0] != '\0' ? errorText : curl_easy_strerror(result);
        throw std::runtime_error("HTTP request to " + url + " failed: " + details);
    }

    curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &response.status);
    return response;
}

}  // namespace th
