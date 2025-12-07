// LiveXr - ArXiv Paper Tracker with ImGui
// Real-time paper tracking with Ollama AI summaries

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "imgui_stdlib.h"

#include "app_state.h"
#include "ui_components.h"

#include <cstdio>

#define GL_SILENCE_DEPRECATION
#include <GLFW/glfw3.h>

static void glfw_error_callback(int error, const char* description) {
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main(int, char**) {
    // Setup GLFW
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) {
        return 1;
    }

    // GL 3.2 + GLSL 150 (macOS)
    const char* glsl_version = "#version 150";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    // Get content scale for HiDPI
    float xscale = 1.0f, yscale = 1.0f;
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (monitor) {
        glfwGetMonitorContentScale(monitor, &xscale, &yscale);
    }
    float main_scale = xscale;

    // Create window
    GLFWwindow* window = glfwCreateWindow(
        static_cast<int>(1400 * main_scale), 
        static_cast<int>(900 * main_scale), 
        "LiveXr - ArXiv Paper Tracker", 
        nullptr, nullptr
    );
    
    if (window == nullptr) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return 1;
    }
    
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);  // Enable vsync

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup style
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);
    
    // Scale fonts for HiDPI
    io.FontGlobalScale = main_scale;
    
    // Customize colors for better aesthetics
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.1f, 0.1f, 0.12f, 1.0f);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.12f, 0.12f, 0.14f, 1.0f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.2f, 0.4f, 0.6f, 0.8f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.3f, 0.5f, 0.7f, 0.9f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.25f, 0.55f, 0.75f, 1.0f);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.25f, 0.35f, 1.0f);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.3f, 0.5f, 0.7f, 1.0f);
    style.Colors[ImGuiCol_TabActive] = ImVec4(0.2f, 0.4f, 0.6f, 1.0f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.2f, 0.4f, 0.6f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.3f, 0.5f, 0.7f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.25f, 0.55f, 0.75f, 1.0f);
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.TabRounding = 4.0f;
    style.WindowRounding = 6.0f;
    style.ChildRounding = 4.0f;
    
    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // Initialize application state
    AppState appState;
    
    // Window state
    bool showSettings = false;
    bool showSearch = false;
    bool showAbout = false;
    
    // Initial fetch - stagger to avoid rate limiting
    appState.fetchCurrentTopic();
    
    // Background color
    ImVec4 clear_color = ImVec4(0.06f, 0.06f, 0.08f, 1.00f);

    // Main loop
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        
        if (glfwGetWindowAttrib(window, GLFW_ICONIFIED) != 0) {
            glfwWaitEventsTimeout(0.1);
            continue;
        }

        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Update application state (process async operations)
        appState.update();
        appState.refreshIfNeeded();

        // Main menu bar
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Refresh Current", "Enter")) {
                    appState.fetchCurrentTopic();
                }
                if (ImGui::MenuItem("Refresh All", "Ctrl+R")) {
                    appState.fetchAllTopics();
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Settings")) {
                    showSettings = true;
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Quit", "Cmd+Q")) {
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                }
                ImGui::EndMenu();
            }
            
            if (ImGui::BeginMenu("View")) {
                if (ImGui::MenuItem("Search Papers", "Cmd+F")) {
                    showSearch = true;
                }
                ImGui::Separator();
                if (ImGui::MenuItem("About")) {
                    showAbout = true;
                }
                ImGui::EndMenu();
            }
            
            // Status on right side
            float statusWidth = 300.0f;
            ImGui::SameLine(ImGui::GetWindowWidth() - statusWidth);
            ImGui::TextDisabled("%s", appState.getStatusMessage().c_str());
            
            ImGui::EndMainMenuBar();
        }

        // Keyboard shortcuts
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_R)) {
            appState.fetchAllTopics();
        }
        if ((io.KeySuper || io.KeyCtrl) && ImGui::IsKeyPressed(ImGuiKey_F)) {
            showSearch = true;
        }

        // Render main layout
        UI::RenderMainLayout(appState);

        // Render popup windows
        UI::RenderSettingsWindow(appState, &showSettings);
        UI::RenderSearchWindow(appState, &showSearch);
        UI::RenderAboutWindow(&showAbout);

        // Rendering
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(clear_color.x, clear_color.y, clear_color.z, clear_color.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
