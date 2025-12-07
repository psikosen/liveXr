#include "ollama_client.h"
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <sstream>
#include <thread>

using json = nlohmann::json;

namespace {
    size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }
    
    struct StreamContext {
        OllamaClient::StreamCallback callback;
        std::string buffer;
    };
    
    size_t StreamWriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        StreamContext* ctx = static_cast<StreamContext*>(userp);
        size_t realsize = size * nmemb;
        ctx->buffer.append((char*)contents, realsize);
        
        // Process complete JSON lines
        size_t pos;
        while ((pos = ctx->buffer.find('\n')) != std::string::npos) {
            std::string line = ctx->buffer.substr(0, pos);
            ctx->buffer.erase(0, pos + 1);
            
            if (!line.empty()) {
                try {
                    json j = json::parse(line);
                    std::string response = j.value("response", "");
                    bool done = j.value("done", false);
                    ctx->callback(response, done);
                } catch (...) {
                    // Ignore parse errors
                }
            }
        }
        
        return realsize;
    }
}

OllamaClient::OllamaClient(const std::string& host, int port)
    : host_(host), port_(port), model_("gemma3:270m") {
}

OllamaClient::~OllamaClient() = default;

std::string OllamaClient::buildUrl(const std::string& endpoint) {
    return "http://" + host_ + ":" + std::to_string(port_) + endpoint;
}

std::string OllamaClient::performRequest(const std::string& endpoint, const std::string& jsonBody) {
    CURL* curl = curl_easy_init();
    std::string response;
    
    if (curl) {
        std::string url = buildUrl(endpoint);
        
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonBody.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 120L);  // 2 minute timeout for LLM
        
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            lastError_ = std::string("CURL error: ") + curl_easy_strerror(res);
            response.clear();
        }
        
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
    
    return response;
}

bool OllamaClient::isAvailable() {
    CURL* curl = curl_easy_init();
    bool available = false;
    
    if (curl) {
        std::string url = buildUrl("/api/tags");
        std::string response;
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 3L);
        
        CURLcode res = curl_easy_perform(curl);
        available = (res == CURLE_OK && !response.empty());
        
        curl_easy_cleanup(curl);
    }
    
    return available;
}

std::string OllamaClient::generateSummary(const std::string& title, const std::string& abstract) {
    std::string prompt = "Please provide a concise 2-3 sentence summary of this research paper. "
                         "Focus on the main contribution and key findings.\n\n"
                         "Title: " + title + "\n\n"
                         "Abstract: " + abstract + "\n\n"
                         "Summary:";
    
    json request = {
        {"model", model_},
        {"prompt", prompt},
        {"stream", false},
        {"options", {
            {"temperature", 0.3},
            {"num_predict", 256}
        }}
    };
    
    std::string response = performRequest("/api/generate", request.dump());
    
    if (response.empty()) {
        return "Error: " + lastError_;
    }
    
    try {
        json j = json::parse(response);
        return j.value("response", "Failed to parse response");
    } catch (const json::exception& e) {
        lastError_ = std::string("JSON parse error: ") + e.what();
        return "Error parsing response: " + lastError_;
    }
}

std::future<std::string> OllamaClient::generateSummaryAsync(const std::string& title, const std::string& abstract) {
    return std::async(std::launch::async, [this, title, abstract]() {
        return generateSummary(title, abstract);
    });
}

void OllamaClient::generateStreaming(const std::string& prompt, StreamCallback callback) {
    CURL* curl = curl_easy_init();
    
    if (curl) {
        std::string url = buildUrl("/api/generate");
        
        json request = {
            {"model", model_},
            {"prompt", prompt},
            {"stream", true},
            {"options", {
                {"temperature", 0.3},
                {"num_predict", 512}
            }}
        };
        
        std::string jsonBody = request.dump();
        
        StreamContext ctx;
        ctx.callback = callback;
        
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonBody.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, StreamWriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &ctx);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 120L);
        
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            lastError_ = std::string("CURL error: ") + curl_easy_strerror(res);
            callback("Error: " + lastError_, true);
        }
        
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }
}
