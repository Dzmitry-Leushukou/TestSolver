#include "ai/chat_client.hpp"

#include <nlohmann/json.hpp>

#include <format>
#include <stdexcept>
#include <utility>
#include <vector>

namespace th {
namespace {

using nlohmann::json;

std::string withoutTrailingSlash(std::string url) {
    while (!url.empty() && url.back() == '/') {
        url.pop_back();
    }
    return url;
}

// Request body in the OpenAI "vision" format: one user message holding
// a text part and an image part (the image is inlined as a data URL).
json buildRequest(std::string_view model, std::string_view prompt, std::string_view pngBase64) {
    const json textPart = {
        {"type", "text"},
        {"text", prompt},
    };
    const json imagePart = {
        {"type", "image_url"},
        {"image_url", {{"url", std::format("data:image/png;base64,{}", pngBase64)}}},
    };
    return {
        {"model", model},
        {"messages", json::array({
            {{"role", "user"}, {"content", json::array({textPart, imagePart})}},
        })},
    };
}

// Most providers return {"error": {"message": "..."}}; fall back to the raw body.
std::string describeHttpError(const HttpResponse& response) {
    const json body = json::parse(response.body, nullptr, /*allow_exceptions=*/false);
    if (body.is_object() && body.contains("error")) {
        const json& error = body["error"];
        if (error.is_object() && error.contains("message") && error["message"].is_string()) {
            return error["message"].get<std::string>();
        }
        if (error.is_string()) {
            return error.get<std::string>();
        }
    }
    return response.body.empty() ? "(empty response body)" : response.body;
}

std::string extractAnswer(const std::string& responseBody) {
    const json body = json::parse(responseBody, nullptr, /*allow_exceptions=*/false);
    if (body.is_discarded()) {
        throw std::runtime_error("API returned invalid JSON: " + responseBody);
    }

    try {
        return body.at("choices").at(0).at("message").at("content").get<std::string>();
    } catch (const json::exception&) {
        throw std::runtime_error("API response has no choices[0].message.content: " +
                                 responseBody);
    }
}

}  // namespace

ChatClient::ChatClient(ChatSettings settings)
    : settings_(std::move(settings)),
      endpoint_(withoutTrailingSlash(settings_.baseUrl) + "/chat/completions") {}

std::string ChatClient::askAboutImage(std::string_view prompt, std::string_view pngBase64,
                                      const CancellationToken& cancel) const {
    const std::string body = buildRequest(settings_.model, prompt, pngBase64).dump();

    std::vector<std::string> headers;
    if (!settings_.apiKey.empty()) {
        headers.push_back("Authorization: Bearer " + settings_.apiKey);
    }

    const HttpResponse response = http_.postJson(endpoint_, body, headers, cancel);
    if (response.status < 200 || response.status >= 300) {
        throw std::runtime_error(
            std::format("API error {}: {}", response.status, describeHttpError(response)));
    }
    return extractAnswer(response.body);
}

}  // namespace th
