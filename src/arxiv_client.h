#pragma once

#include "paper.h"
#include <functional>
#include <future>
#include <string>
#include <vector>

class ArxivClient {
public:
    ArxivClient();
    ~ArxivClient();
    
    // Fetch papers for a category (async)
    std::future<std::vector<Paper>> fetchPapersAsync(const std::string& category, int maxResults = 50);
    
    // Fetch papers synchronously
    std::vector<Paper> fetchPapers(const std::string& category, int maxResults = 50);
    
    // Search papers
    std::vector<Paper> searchPapers(const std::string& query, int maxResults = 20);
    
    // Get last error
    std::string getLastError() const { return lastError_; }
    
private:
    std::string performRequest(const std::string& url);
    std::vector<Paper> parseAtomFeed(const std::string& xml);
    
    std::string lastError_;
};
