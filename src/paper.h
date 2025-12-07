#pragma once

#include <string>
#include <vector>
#include <chrono>

struct Paper {
    std::string id;           // ArXiv ID (e.g., "2312.12345")
    std::string title;
    std::string abstract;
    std::vector<std::string> authors;
    std::string category;
    std::string published;
    std::string updated;
    std::string pdfUrl;
    std::string webUrl;
    
    // UI state
    bool selected = false;
    bool summaryFetched = false;
    std::string ollamaSummary;
    
    std::string getAuthorsString() const {
        std::string result;
        for (size_t i = 0; i < authors.size(); ++i) {
            if (i > 0) result += ", ";
            if (i == 3 && authors.size() > 4) {
                result += "et al.";
                break;
            }
            result += authors[i];
        }
        return result;
    }
    
    std::string getShortTitle(size_t maxLen = 80) const {
        if (title.length() <= maxLen) return title;
        return title.substr(0, maxLen - 3) + "...";
    }
};

struct Topic {
    std::string name;
    std::string arxivCategory;  // ArXiv category code
    std::vector<Paper> papers;
    std::chrono::system_clock::time_point lastFetch;
    bool isFetching = false;
    std::string fetchError;
};

// ArXiv category definitions
inline std::vector<Topic> getDefaultTopics() {
    return {
        {"Machine Learning", "cs.LG", {}, {}, false, ""},
        {"Computer Vision", "cs.CV", {}, {}, false, ""},
        {"NLP", "cs.CL", {}, {}, false, ""},
        {"AI General", "cs.AI", {}, {}, false, ""},
        {"Robotics", "cs.RO", {}, {}, false, ""},
        {"Neural/Evolutionary", "cs.NE", {}, {}, false, ""},
        {"Stat ML", "stat.ML", {}, {}, false, ""},
        {"Physics AI", "physics.comp-ph", {}, {}, false, ""},
        {"Quantum Computing", "quant-ph", {}, {}, false, ""},
        {"Math Optimization", "math.OC", {}, {}, false, ""},
    };
}
