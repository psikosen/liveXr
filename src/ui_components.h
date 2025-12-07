#pragma once

#include "app_state.h"
#include "imgui.h"
#include <string>

// UI Component functions
namespace UI {

// Main layout renderer
void RenderMainLayout(AppState& state);

// Individual panels
void RenderLivePanel(AppState& state);
void RenderDetailPanel(AppState& state);

// Helper windows
void RenderSettingsWindow(AppState& state, bool* open);
void RenderSearchWindow(AppState& state, bool* open);
void RenderAboutWindow(bool* open);

// Utility functions
void OpenInBrowser(const std::string& url);

} // namespace UI
