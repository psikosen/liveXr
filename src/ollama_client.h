#pragma once

#include <string>
#include <functional>
#include <future>

class OllamaClient {
public:
    OllamaClient(const std::string& host = "localhost", int port = 11434);
    ~OllamaClient();
    
    // Set model to use
    void setModel(const std::string& model) { model_ = model; }
    std::string getModel() const { return model_; }
    
    // Generate summary asynchronously
    std::future<std::string> generateSummaryAsync(const std::string& title, const std::string& abstract);
    
    // Generate summary synchronously
    std::string generateSummary(const std::string& title, const std::string& abstract);
    
    // Streaming callback type
    using StreamCallback = std::function<void(const std::string& chunk, bool done)>;
    
    // Generate with streaming
    void generateStreaming(const std::string& prompt, StreamCallback callback);
    
    // Check if Ollama is available
    bool isAvailable();
    
    // Get last error
    std::string getLastError() const { return lastError_; }
    
    // Set host/port
    void setEndpoint(const std::string& host, int port) {
        host_ = host;
        port_ = port;
    }
    
private:
    std::string performRequest(const std::string& endpoint, const std::string& jsonBody);
    std::string buildUrl(const std::string& endpoint);
    
    std::string host_;
    int port_;
    std::string model_;
    std::string lastError_;
};
