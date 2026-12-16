#pragma once

#include "common/cancellation_token.hpp"
#include "net/http_client.hpp"

#include <string>
#include <string_view>

namespace th {

struct ChatSettings {
    std::string baseUrl;  // e.g. https://api.openai.com/v1
    std::string apiKey;   // may be empty for local servers
    std::string model;
};

// Client for any OpenAI-compatible `/chat/completions` endpoint.
// Every call is a fresh, single-message conversation: no history is kept.
class ChatClient {
public:
    explicit ChatClient(ChatSettings settings);

    // Sends `prompt` together with a PNG image and returns the model's text answer.
    // Throws OperationCancelled if cancelled, std::runtime_error on any failure.
    std::string askAboutImage(std::string_view prompt, std::string_view pngBase64,
                              const CancellationToken& cancel) const;

private:
    ChatSettings settings_;
    std::string endpoint_;
    HttpClient http_;
};

}  // namespace th
