#include "app_state.h"
#include <algorithm>

AppState::AppState() {
    arxiv_ = std::make_unique<ArxivClient>();
    ollama_ = std::make_unique<OllamaClient>();
    topics_ = getDefaultTopics();
    lastGlobalRefresh_ = std::chrono::system_clock::now();
    
    // Check Ollama availability in background
    std::thread([this]() {
        ollamaAvailable_ = ollama_->isAvailable();
    }).detach();
}

AppState::~AppState() = default;

void AppState::setCurrentTopicIndex(int idx) {
    if (idx >= 0 && idx < static_cast<int>(topics_.size())) {
        currentTopicIdx_ = idx;
    }
}

Topic* AppState::getCurrentTopic() {
    if (currentTopicIdx_ >= 0 && currentTopicIdx_ < static_cast<int>(topics_.size())) {
        return &topics_[currentTopicIdx_];
    }
    return nullptr;
}

Paper* AppState::getSelectedPaper() {
    if (selectedTopicIdx_ >= 0 && selectedTopicIdx_ < static_cast<int>(topics_.size())) {
        auto& topic = topics_[selectedTopicIdx_];
        if (selectedPaperIdx_ >= 0 && selectedPaperIdx_ < static_cast<int>(topic.papers.size())) {
            return &topic.papers[selectedPaperIdx_];
        }
    }
    return nullptr;
}

void AppState::setSelectedPaper(int topicIdx, int paperIdx) {
    // Clear previous selection
    if (auto* paper = getSelectedPaper()) {
        paper->selected = false;
    }
    
    selectedTopicIdx_ = topicIdx;
    selectedPaperIdx_ = paperIdx;
    
    // Set new selection
    if (auto* paper = getSelectedPaper()) {
        paper->selected = true;
    }
}

void AppState::clearSelection() {
    if (auto* paper = getSelectedPaper()) {
        paper->selected = false;
    }
    selectedTopicIdx_ = -1;
    selectedPaperIdx_ = -1;
}

void AppState::fetchCurrentTopic() {
    if (currentTopicIdx_ < 0 || currentTopicIdx_ >= static_cast<int>(topics_.size())) {
        return;
    }
    
    auto& topic = topics_[currentTopicIdx_];
    if (topic.isFetching) {
        return;  // Already fetching
    }
    
    topic.isFetching = true;
    topic.fetchError.clear();
    
    std::lock_guard<std::mutex> lock(fetchMutex_);
    pendingFetches_.push_back({
        currentTopicIdx_,
        arxiv_->fetchPapersAsync(topic.arxivCategory, maxPapersPerTopic_)
    });
}

void AppState::fetchAllTopics() {
    for (int i = 0; i < static_cast<int>(topics_.size()); ++i) {
        auto& topic = topics_[i];
        if (!topic.isFetching) {
            topic.isFetching = true;
            topic.fetchError.clear();
            
            std::lock_guard<std::mutex> lock(fetchMutex_);
            pendingFetches_.push_back({
                i,
                arxiv_->fetchPapersAsync(topic.arxivCategory, maxPapersPerTopic_)
            });
        }
    }
    lastGlobalRefresh_ = std::chrono::system_clock::now();
}

void AppState::refreshIfNeeded() {
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::minutes>(now - lastGlobalRefresh_);
    
    if (elapsed.count() >= refreshIntervalMinutes_) {
        fetchAllTopics();
    }
}

void AppState::generateSummary(Paper& paper) {
    if (!ollamaAvailable_ || paper.summaryFetched) {
        return;
    }
    
    // Find paper indices
    for (int ti = 0; ti < static_cast<int>(topics_.size()); ++ti) {
        for (int pi = 0; pi < static_cast<int>(topics_[ti].papers.size()); ++pi) {
            if (&topics_[ti].papers[pi] == &paper) {
                std::lock_guard<std::mutex> lock(summaryMutex_);
                pendingSummaries_.push_back({
                    ti, pi,
                    ollama_->generateSummaryAsync(paper.title, paper.abstract)
                });
                return;
            }
        }
    }
}

void AppState::checkOllamaStatus() {
    std::thread([this]() {
        ollamaAvailable_ = ollama_->isAvailable();
    }).detach();
}

void AppState::setOllamaModel(const std::string& model) {
    ollama_->setModel(model);
}

std::string AppState::getOllamaModel() const {
    return ollama_->getModel();
}

void AppState::searchPapers(const std::string& query) {
    if (query.empty() || isSearching_) {
        return;
    }
    
    searchQuery_ = query;
    isSearching_ = true;
    
    searchFuture_ = std::async(std::launch::async, [this, query]() {
        return arxiv_->searchPapers(query, 30);
    });
}

std::string AppState::getStatusMessage() const {
    int fetchingCount = 0;
    for (const auto& topic : topics_) {
        if (topic.isFetching) fetchingCount++;
    }
    
    if (fetchingCount > 0) {
        return "Fetching " + std::to_string(fetchingCount) + " topic(s)...";
    }
    
    if (isSearching_) {
        return "Searching...";
    }
    
    if (!lastError_.empty()) {
        return "Error: " + lastError_;
    }
    
    // Calculate time until next refresh
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::minutes>(now - lastGlobalRefresh_);
    int remaining = refreshIntervalMinutes_ - static_cast<int>(elapsed.count());
    
    if (remaining > 0) {
        return "Next refresh in " + std::to_string(remaining) + " min";
    }
    
    return "Ready";
}

void AppState::update() {
    processPendingFetches();
    processPendingSummaries();
    
    // Check search completion
    if (isSearching_ && searchFuture_.valid()) {
        if (searchFuture_.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
            try {
                searchResults_ = searchFuture_.get();
            } catch (const std::exception& e) {
                lastError_ = e.what();
            }
            isSearching_ = false;
        }
    }
}

void AppState::processPendingFetches() {
    std::lock_guard<std::mutex> lock(fetchMutex_);
    
    auto it = pendingFetches_.begin();
    while (it != pendingFetches_.end()) {
        if (it->future.valid() && 
            it->future.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
            
            try {
                auto papers = it->future.get();
                if (it->topicIdx >= 0 && it->topicIdx < static_cast<int>(topics_.size())) {
                    topics_[it->topicIdx].papers = std::move(papers);
                    topics_[it->topicIdx].lastFetch = std::chrono::system_clock::now();
                    topics_[it->topicIdx].isFetching = false;
                    
                    if (topics_[it->topicIdx].papers.empty()) {
                        topics_[it->topicIdx].fetchError = arxiv_->getLastError();
                    }
                }
            } catch (const std::exception& e) {
                if (it->topicIdx >= 0 && it->topicIdx < static_cast<int>(topics_.size())) {
                    topics_[it->topicIdx].fetchError = e.what();
                    topics_[it->topicIdx].isFetching = false;
                }
            }
            
            it = pendingFetches_.erase(it);
        } else {
            ++it;
        }
    }
}

void AppState::processPendingSummaries() {
    std::lock_guard<std::mutex> lock(summaryMutex_);
    
    auto it = pendingSummaries_.begin();
    while (it != pendingSummaries_.end()) {
        if (it->future.valid() && 
            it->future.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
            
            try {
                std::string summary = it->future.get();
                if (it->topicIdx >= 0 && it->topicIdx < static_cast<int>(topics_.size())) {
                    auto& topic = topics_[it->topicIdx];
                    if (it->paperIdx >= 0 && it->paperIdx < static_cast<int>(topic.papers.size())) {
                        topic.papers[it->paperIdx].ollamaSummary = summary;
                        topic.papers[it->paperIdx].summaryFetched = true;
                    }
                }
            } catch (const std::exception& e) {
                // Silently ignore summary errors
            }
            
            it = pendingSummaries_.erase(it);
        } else {
            ++it;
        }
    }
}
