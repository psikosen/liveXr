#include "ui_components.h"
#include "imgui_stdlib.h"
#include <cstdlib>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace UI {

namespace {
    // Color scheme
    const ImVec4 COL_HEADER = ImVec4(0.2f, 0.6f, 0.9f, 1.0f);
    const ImVec4 COL_SELECTED = ImVec4(0.3f, 0.7f, 0.4f, 0.6f);
    const ImVec4 COL_FETCHING = ImVec4(0.9f, 0.7f, 0.2f, 1.0f);
    const ImVec4 COL_ERROR = ImVec4(0.9f, 0.3f, 0.3f, 1.0f);
    const ImVec4 COL_OLLAMA_OK = ImVec4(0.3f, 0.9f, 0.3f, 1.0f);
    const ImVec4 COL_OLLAMA_OFF = ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
    
    std::string formatTimeAgo(const std::chrono::system_clock::time_point& tp) {
        if (tp.time_since_epoch().count() == 0) {
            return "Never";
        }
        
        auto now = std::chrono::system_clock::now();
        auto diff = std::chrono::duration_cast<std::chrono::minutes>(now - tp).count();
        
        if (diff < 1) return "Just now";
        if (diff < 60) return std::to_string(diff) + " min ago";
        if (diff < 1440) return std::to_string(diff / 60) + " hr ago";
        return std::to_string(diff / 1440) + " day(s) ago";
    }
}

void OpenInBrowser(const std::string& url) {
#ifdef __APPLE__
    std::string cmd = "open \"" + url + "\"";
#elif _WIN32
    std::string cmd = "start \"" + url + "\"";
#else
    std::string cmd = "xdg-open \"" + url + "\"";
#endif
    std::system(cmd.c_str());
}

void RenderMainLayout(AppState& state) {
    // Get window dimensions
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | 
                                    ImGuiWindowFlags_NoCollapse |
                                    ImGuiWindowFlags_NoResize |
                                    ImGuiWindowFlags_NoMove |
                                    ImGuiWindowFlags_NoBringToFrontOnFocus |
                                    ImGuiWindowFlags_NoNavFocus;
    
    ImGui::Begin("MainWindow", nullptr, window_flags);
    
    // Split into two panels
    float panelWidth = ImGui::GetContentRegionAvail().x * 0.55f;
    
    // Left panel - Live View
    ImGui::BeginChild("LivePanel", ImVec2(panelWidth, 0), true);
    RenderLivePanel(state);
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Right panel - Detail View
    ImGui::BeginChild("DetailPanel", ImVec2(0, 0), true);
    RenderDetailPanel(state);
    ImGui::EndChild();
    
    ImGui::End();
}

void RenderLivePanel(AppState& state) {
    // Header with status
    ImGui::TextColored(COL_HEADER, "📡 ArXiv Live Feed");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 200);
    
    // Ollama status indicator
    if (state.isOllamaAvailable()) {
        ImGui::TextColored(COL_OLLAMA_OK, "● Ollama");
    } else {
        ImGui::TextColored(COL_OLLAMA_OFF, "○ Ollama");
    }
    ImGui::SameLine();
    ImGui::Text("| %s", state.getStatusMessage().c_str());
    
    ImGui::Separator();
    
    // Topic tabs
    auto& topics = state.getTopics();
    
    if (ImGui::BeginTabBar("TopicTabs", ImGuiTabBarFlags_Reorderable | ImGuiTabBarFlags_FittingPolicyScroll)) {
        for (int i = 0; i < static_cast<int>(topics.size()); ++i) {
            auto& topic = topics[i];
            
            // Tab label with paper count
            std::string label = topic.name;
            if (!topic.papers.empty()) {
                label += " (" + std::to_string(topic.papers.size()) + ")";
            }
            if (topic.isFetching) {
                label += " ⟳";
            }
            
            ImGuiTabItemFlags tabFlags = 0;
            if (topic.isFetching) {
                ImGui::PushStyleColor(ImGuiCol_Tab, COL_FETCHING);
                ImGui::PushStyleColor(ImGuiCol_TabActive, COL_FETCHING);
            }
            
            if (ImGui::BeginTabItem(label.c_str(), nullptr, tabFlags)) {
                state.setCurrentTopicIndex(i);
                
                // Controls row
                ImGui::Text("Last updated: %s", formatTimeAgo(topic.lastFetch).c_str());
                ImGui::SameLine();
                
                if (ImGui::Button("Refresh") || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
                    state.fetchCurrentTopic();
                }
                ImGui::SameLine();
                if (ImGui::Button("Refresh All")) {
                    state.fetchAllTopics();
                }
                
                if (!topic.fetchError.empty()) {
                    ImGui::TextColored(COL_ERROR, "Error: %s", topic.fetchError.c_str());
                }
                
                ImGui::Separator();
                
                // Papers list
                ImGui::BeginChild("PapersList", ImVec2(0, 0), false);
                
                for (int j = 0; j < static_cast<int>(topic.papers.size()); ++j) {
                    auto& paper = topic.papers[j];
                    
                    ImGui::PushID(j);
                    
                    // Highlight selected
                    if (paper.selected) {
                        ImGui::PushStyleColor(ImGuiCol_Header, COL_SELECTED);
                        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, COL_SELECTED);
                    }
                    
                    // Selectable paper entry
                    bool isOpen = ImGui::CollapsingHeader(paper.getShortTitle().c_str(), 
                        ImGuiTreeNodeFlags_AllowOverlap);
                    
                    // Click detection for selection
                    if (ImGui::IsItemClicked()) {
                        state.setSelectedPaper(i, j);
                    }
                    
                    // Quick action buttons on same line
                    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 80);
                    if (ImGui::SmallButton("Web")) {
                        OpenInBrowser(paper.webUrl);
                    }
                    ImGui::SameLine();
                    if (ImGui::SmallButton("PDF")) {
                        OpenInBrowser(paper.pdfUrl);
                    }
                    
                    if (isOpen) {
                        ImGui::Indent();
                        ImGui::TextWrapped("Authors: %s", paper.getAuthorsString().c_str());
                        ImGui::TextWrapped("Category: %s", paper.category.c_str());
                        ImGui::TextWrapped("ID: %s", paper.id.c_str());
                        
                        // Show abstract preview
                        std::string abstractPreview = paper.abstract;
                        if (abstractPreview.length() > 300) {
                            abstractPreview = abstractPreview.substr(0, 300) + "...";
                        }
                        ImGui::TextWrapped("%s", abstractPreview.c_str());
                        
                        ImGui::Unindent();
                    }
                    
                    if (paper.selected) {
                        ImGui::PopStyleColor(2);
                    }
                    
                    ImGui::PopID();
                }
                
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            
            if (topic.isFetching) {
                ImGui::PopStyleColor(2);
            }
        }
        
        ImGui::EndTabBar();
    }
}

void RenderDetailPanel(AppState& state) {
    ImGui::TextColored(COL_HEADER, "📄 Paper Details");
    ImGui::Separator();
    
    Paper* paper = state.getSelectedPaper();
    
    if (!paper) {
        ImGui::TextDisabled("Select a paper from the live feed to view details.");
        ImGui::Spacing();
        ImGui::TextDisabled("Tips:");
        ImGui::BulletText("Press Enter to refresh the current topic");
        ImGui::BulletText("Click 'Refresh All' or wait for hourly auto-refresh");
        ImGui::BulletText("Click on a paper title to select it");
        ImGui::BulletText("Use 'Web' or 'PDF' buttons for quick access");
        return;
    }
    
    // Title
    ImGui::PushTextWrapPos(ImGui::GetContentRegionAvail().x);
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "%s", paper->title.c_str());
    ImGui::PopTextWrapPos();
    
    ImGui::Spacing();
    
    // Metadata
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "ID: %s | Category: %s", 
                       paper->id.c_str(), paper->category.c_str());
    
    ImGui::Spacing();
    
    // Authors
    ImGui::Text("Authors:");
    ImGui::SameLine();
    ImGui::PushTextWrapPos(ImGui::GetContentRegionAvail().x);
    ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.9f, 1.0f), "%s", paper->getAuthorsString().c_str());
    ImGui::PopTextWrapPos();
    
    ImGui::Spacing();
    ImGui::Separator();
    
    // Action buttons
    if (ImGui::Button("🌐 View on Web", ImVec2(150, 30))) {
        OpenInBrowser(paper->webUrl);
    }
    ImGui::SameLine();
    if (ImGui::Button("📥 Download PDF", ImVec2(150, 30))) {
        OpenInBrowser(paper->pdfUrl);
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    
    // Abstract section
    ImGui::TextColored(COL_HEADER, "Abstract");
    ImGui::BeginChild("AbstractScroll", ImVec2(0, 200), true);
    ImGui::PushTextWrapPos(ImGui::GetContentRegionAvail().x);
    ImGui::TextWrapped("%s", paper->abstract.c_str());
    ImGui::PopTextWrapPos();
    ImGui::EndChild();
    
    ImGui::Spacing();
    ImGui::Separator();
    
    // Ollama Summary section
    ImGui::TextColored(COL_HEADER, "🤖 AI Summary (Ollama)");
    
    if (!state.isOllamaAvailable()) {
        ImGui::TextColored(COL_OLLAMA_OFF, "Ollama not available. Start Ollama to enable AI summaries.");
        if (ImGui::Button("Check Ollama Status")) {
            state.checkOllamaStatus();
        }
    } else {
        ImGui::Text("Model: %s", state.getOllamaModel().c_str());
        ImGui::SameLine();
        
        if (!paper->summaryFetched) {
            if (ImGui::Button("Generate Summary")) {
                state.generateSummary(*paper);
            }
        }
        
        if (!paper->ollamaSummary.empty()) {
            ImGui::BeginChild("SummaryScroll", ImVec2(0, 150), true);
            ImGui::PushTextWrapPos(ImGui::GetContentRegionAvail().x);
            ImGui::TextWrapped("%s", paper->ollamaSummary.c_str());
            ImGui::PopTextWrapPos();
            ImGui::EndChild();
        } else if (paper->summaryFetched) {
            ImGui::TextDisabled("Summary generation completed but returned empty.");
        } else {
            ImGui::TextDisabled("Click 'Generate Summary' to get an AI-generated summary.");
        }
    }
}

void RenderSettingsWindow(AppState& state, bool* open) {
    if (!*open) return;
    
    ImGui::SetNextWindowSize(ImVec2(400, 300), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Settings", open)) {
        ImGui::TextColored(COL_HEADER, "General Settings");
        ImGui::Separator();
        
        int maxPapers = state.getMaxPapersPerTopic();
        if (ImGui::SliderInt("Papers per topic", &maxPapers, 10, 100)) {
            state.setMaxPapersPerTopic(maxPapers);
        }
        
        int refreshInterval = state.getRefreshIntervalMinutes();
        if (ImGui::SliderInt("Refresh interval (minutes)", &refreshInterval, 15, 180)) {
            state.setRefreshIntervalMinutes(refreshInterval);
        }
        
        ImGui::Spacing();
        ImGui::TextColored(COL_HEADER, "Ollama Settings");
        ImGui::Separator();
        
        static std::string model = state.getOllamaModel();
        if (ImGui::InputText("Model", &model)) {
            state.setOllamaModel(model);
        }
        
        ImGui::SameLine();
        if (ImGui::Button("Check")) {
            state.checkOllamaStatus();
        }
        
        if (state.isOllamaAvailable()) {
            ImGui::TextColored(COL_OLLAMA_OK, "✓ Ollama is running");
        } else {
            ImGui::TextColored(COL_ERROR, "✗ Ollama not available");
        }
        
        ImGui::Spacing();
        ImGui::TextDisabled("Common models: llama3.2, mistral, codellama, phi3");
    }
    ImGui::End();
}

void RenderSearchWindow(AppState& state, bool* open) {
    if (!*open) return;
    
    ImGui::SetNextWindowSize(ImVec2(500, 400), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Search ArXiv", open)) {
        static std::string searchQuery;
        
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 80);
        bool enterPressed = ImGui::InputText("##search", &searchQuery, 
            ImGuiInputTextFlags_EnterReturnsTrue);
        
        ImGui::SameLine();
        if ((ImGui::Button("Search") || enterPressed) && !searchQuery.empty()) {
            state.searchPapers(searchQuery);
        }
        
        if (state.isSearching()) {
            ImGui::TextColored(COL_FETCHING, "Searching...");
        }
        
        ImGui::Separator();
        
        auto& results = state.getSearchResults();
        if (!results.empty()) {
            ImGui::Text("Found %zu papers for \"%s\"", results.size(), state.getSearchQuery().c_str());
            
            ImGui::BeginChild("SearchResults", ImVec2(0, 0), false);
            
            for (int i = 0; i < static_cast<int>(results.size()); ++i) {
                auto& paper = results[i];
                ImGui::PushID(i);
                
                if (ImGui::CollapsingHeader(paper.getShortTitle().c_str())) {
                    ImGui::Indent();
                    ImGui::TextWrapped("Authors: %s", paper.getAuthorsString().c_str());
                    ImGui::TextWrapped("Category: %s", paper.category.c_str());
                    
                    if (ImGui::Button("Web")) {
                        OpenInBrowser(paper.webUrl);
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("PDF")) {
                        OpenInBrowser(paper.pdfUrl);
                    }
                    
                    ImGui::Unindent();
                }
                
                ImGui::PopID();
            }
            
            ImGui::EndChild();
        } else if (!state.getSearchQuery().empty() && !state.isSearching()) {
            ImGui::TextDisabled("No results found.");
        }
    }
    ImGui::End();
}

void RenderAboutWindow(bool* open) {
    if (!*open) return;
    
    ImGui::SetNextWindowSize(ImVec2(400, 250), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("About LiveXr", open)) {
        ImGui::TextColored(COL_HEADER, "LiveXr - ArXiv Paper Tracker");
        ImGui::Separator();
        
        ImGui::Text("Version: 1.0.0");
        ImGui::Spacing();
        
        ImGui::TextWrapped("A real-time ArXiv paper tracking application with AI-powered "
                          "summaries via Ollama integration.");
        
        ImGui::Spacing();
        ImGui::TextColored(COL_HEADER, "Features");
        ImGui::BulletText("Live ArXiv feed with multiple topic tabs");
        ImGui::BulletText("Hourly automatic refresh");
        ImGui::BulletText("Manual refresh with Enter key");
        ImGui::BulletText("AI summaries via Ollama");
        ImGui::BulletText("Quick web/PDF access");
        
        ImGui::Spacing();
        ImGui::TextColored(COL_HEADER, "Built with");
        ImGui::BulletText("Dear ImGui");
        ImGui::BulletText("GLFW + OpenGL");
        ImGui::BulletText("libcurl");
        ImGui::BulletText("pugixml + nlohmann/json");
    }
    ImGui::End();
}

} // namespace UI
