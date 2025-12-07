#include "arxiv_client.h"
#include <curl/curl.h>
#include <pugixml.hpp>
#include <sstream>
#include <thread>
#include <algorithm>

namespace {
    size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }
    
    std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\n\r");
        if (first == std::string::npos) return "";
        size_t last = str.find_last_not_of(" \t\n\r");
        return str.substr(first, last - first + 1);
    }
    
    std::string cleanText(const std::string& str) {
        std::string result = trim(str);
        // Replace multiple whitespace with single space
        auto new_end = std::unique(result.begin(), result.end(),
            [](char a, char b) { return std::isspace(a) && std::isspace(b); });
        result.erase(new_end, result.end());
        // Replace newlines with spaces
        std::replace(result.begin(), result.end(), '\n', ' ');
        return result;
    }
    
    std::string extractArxivId(const std::string& url) {
        // Extract ID from URL like http://arxiv.org/abs/2312.12345v1
        size_t pos = url.rfind('/');
        if (pos != std::string::npos) {
            std::string id = url.substr(pos + 1);
            // Remove version suffix if present
            size_t vpos = id.find('v');
            if (vpos != std::string::npos) {
                id = id.substr(0, vpos);
            }
            return id;
        }
        return url;
    }
}

ArxivClient::ArxivClient() {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

ArxivClient::~ArxivClient() {
    curl_global_cleanup();
}

std::string ArxivClient::performRequest(const std::string& url) {
    CURL* curl = curl_easy_init();
    std::string response;
    
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_USERAGENT, "LiveXr-ArxivViewer/1.0");
        
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            lastError_ = std::string("CURL error: ") + curl_easy_strerror(res);
            response.clear();
        }
        
        curl_easy_cleanup(curl);
    }
    
    return response;
}

std::vector<Paper> ArxivClient::parseAtomFeed(const std::string& xml) {
    std::vector<Paper> papers;
    pugi::xml_document doc;
    
    pugi::xml_parse_result result = doc.load_string(xml.c_str());
    if (!result) {
        lastError_ = std::string("XML parse error: ") + result.description();
        return papers;
    }
    
    // ArXiv uses Atom namespace
    pugi::xml_node feed = doc.child("feed");
    
    for (pugi::xml_node entry = feed.child("entry"); entry; entry = entry.next_sibling("entry")) {
        Paper paper;
        
        // ID (URL)
        paper.webUrl = entry.child_value("id");
        paper.id = extractArxivId(paper.webUrl);
        
        // Title
        paper.title = cleanText(entry.child_value("title"));
        
        // Abstract/Summary
        paper.abstract = cleanText(entry.child_value("summary"));
        
        // Authors
        for (pugi::xml_node author = entry.child("author"); author; author = author.next_sibling("author")) {
            std::string name = author.child_value("name");
            if (!name.empty()) {
                paper.authors.push_back(name);
            }
        }
        
        // Dates
        paper.published = entry.child_value("published");
        paper.updated = entry.child_value("updated");
        
        // Category
        pugi::xml_node category = entry.child("arxiv:primary_category");
        if (!category) {
            category = entry.child("category");
        }
        if (category) {
            paper.category = category.attribute("term").as_string();
        }
        
        // PDF Link
        for (pugi::xml_node link = entry.child("link"); link; link = link.next_sibling("link")) {
            std::string title = link.attribute("title").as_string();
            std::string type = link.attribute("type").as_string();
            if (title == "pdf" || type == "application/pdf") {
                paper.pdfUrl = link.attribute("href").as_string();
                break;
            }
        }
        
        // Fallback PDF URL
        if (paper.pdfUrl.empty() && !paper.id.empty()) {
            paper.pdfUrl = "https://arxiv.org/pdf/" + paper.id + ".pdf";
        }
        
        if (!paper.title.empty()) {
            papers.push_back(paper);
        }
    }
    
    return papers;
}

std::vector<Paper> ArxivClient::fetchPapers(const std::string& category, int maxResults) {
    // Build ArXiv API URL
    // Using sortBy=submittedDate to get latest papers
    std::string url = "http://export.arxiv.org/api/query?"
                      "search_query=cat:" + category + 
                      "&sortBy=submittedDate&sortOrder=descending"
                      "&start=0&max_results=" + std::to_string(maxResults);
    
    std::string response = performRequest(url);
    if (response.empty()) {
        return {};
    }
    
    return parseAtomFeed(response);
}

std::future<std::vector<Paper>> ArxivClient::fetchPapersAsync(const std::string& category, int maxResults) {
    return std::async(std::launch::async, [this, category, maxResults]() {
        return fetchPapers(category, maxResults);
    });
}

std::vector<Paper> ArxivClient::searchPapers(const std::string& query, int maxResults) {
    // URL encode the query
    CURL* curl = curl_easy_init();
    std::string encodedQuery;
    if (curl) {
        char* encoded = curl_easy_escape(curl, query.c_str(), static_cast<int>(query.length()));
        if (encoded) {
            encodedQuery = encoded;
            curl_free(encoded);
        }
        curl_easy_cleanup(curl);
    }
    
    std::string url = "http://export.arxiv.org/api/query?"
                      "search_query=all:" + encodedQuery + 
                      "&sortBy=submittedDate&sortOrder=descending"
                      "&start=0&max_results=" + std::to_string(maxResults);
    
    std::string response = performRequest(url);
    if (response.empty()) {
        return {};
    }
    
    return parseAtomFeed(response);
}
