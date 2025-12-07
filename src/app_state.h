#pragma once

#include "paper.h"
#include "arxiv_client.h"
#include "ollama_client.h"
#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

class AppState {
public:
    AppState();
    ~AppState();
    
    // Topic management
    std::vector<Topic>& getTopics() { return topics_; }
    int getCurrentTopicIndex() const { return currentTopicIdx_; }
    void setCurrentTopicIndex(int idx);
    Topic* getCurrentTopic();
    
    // Paper management
    Paper* getSelectedPaper();
    void setSelectedPaper(int topicIdx, int paperIdx);
    void clearSelection();
    
    // Fetch operations
    void fetchCurrentTopic();
    void fetchAllTopics();
    void refreshIfNeeded();  // Called every frame to check hourly refresh
    
    // Ollama operations
    void generateSummary(Paper& paper);
    bool isOllamaAvailable() const { return ollamaAvailable_; }
    void checkOllamaStatus();
    
    // Ollama settings
    void setOllamaModel(const std::string& model);
    std::string getOllamaModel() const;
    
    // Search
    void searchPapers(const std::string& query);
    std::vector<Paper>& getSearchResults() { return searchResults_; }
    bool isSearching() const { return isSearching_; }
    void clearSearch() { searchResults_.clear(); searchQuery_.clear(); }
    std::string getSearchQuery() const { return searchQuery_; }
    
    // Status
    std::string getStatusMessage() const;
    bool hasError() const { return !lastError_.empty(); }
    std::string getLastError() const { return lastError_; }
    void clearError() { lastError_.clear(); }
    
    // Update - call from main loop
    void update();
    
    // Settings
    int getMaxPapersPerTopic() const { return maxPapersPerTopic_; }
    void setMaxPapersPerTopic(int max) { maxPapersPerTopic_ = max; }
    int getRefreshIntervalMinutes() const { return refreshIntervalMinutes_; }
    void setRefreshIntervalMinutes(int mins) { refreshIntervalMinutes_ = mins; }
    
private:
    void processPendingFetches();
    void processPendingSummaries();
    
    std::vector<Topic> topics_;
    int currentTopicIdx_ = 0;
    int selectedTopicIdx_ = -1;
    int selectedPaperIdx_ = -1;
    
    std::unique_ptr<ArxivClient> arxiv_;
    std::unique_ptr<OllamaClient> ollama_;
    
    // Async fetch tracking
    struct PendingFetch {
        int topicIdx;
        std::future<std::vector<Paper>> future;
    };
    std::vector<PendingFetch> pendingFetches_;
    std::mutex fetchMutex_;
    
    // Async summary tracking
    struct PendingSummary {
        int topicIdx;
        int paperIdx;
        std::future<std::string> future;
    };
    std::vector<PendingSummary> pendingSummaries_;
    std::mutex summaryMutex_;
    
    // Search
    std::vector<Paper> searchResults_;
    std::string searchQuery_;
    std::future<std::vector<Paper>> searchFuture_;
    std::atomic<bool> isSearching_{false};
    
    // Status
    std::string lastError_;
    std::atomic<bool> ollamaAvailable_{false};
    
    // Settings
    int maxPapersPerTopic_ = 50;
    int refreshIntervalMinutes_ = 60;
    std::chrono::system_clock::time_point lastGlobalRefresh_;
};
