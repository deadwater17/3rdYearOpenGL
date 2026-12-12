#include "performance_monitor.h"


bool PerformanceMonitor::Initialise(GLFWwindow* mainWindow)
{
    m_mainWindow = mainWindow;

    // Create a second GLFW window sharing the main context
    m_PerformanceWindow = glfwCreateWindow(
        450,
        350,
        "Performance Monitor",
        nullptr,
        mainWindow
    );

    if (m_PerformanceWindow == nullptr)
        return false;

    glfwMakeContextCurrent(m_PerformanceWindow);

    // No vsync on this window. Every swap would otherwise wait for the screen refresh,
    // and with two windows that would cap (and distort) the frame rate being measured.
    glfwSwapInterval(0);

    // Initialise ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(m_PerformanceWindow, true);
    ImGui_ImplOpenGL3_Init("#version 450");

    // Return to the main OpenGL context
    glfwMakeContextCurrent(m_mainWindow);

    return true;
}

void PerformanceMonitor::Render(double fps, double frameTime, const GPUMonitor& gpuMonitor)
{
    // Switch to monitor context
    glfwMakeContextCurrent(m_PerformanceWindow);

    // Start ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Performance interface
    ImGui::Begin("Performance Statistics");

    ImGui::Text("FPS: %.1f", fps);
    ImGui::Text("Frame Time: %.1f", frameTime);

    ImGui::Separator();

    ImGui::Text("GPU Statistics");

    if (gpuMonitor.IsAvailable())
    {
        ImGui::Text("GPU: %s", gpuMonitor.GetGPUName().c_str());
        ImGui::Text("GPU Utilisation: %u%%", gpuMonitor.GetGPUUtilisation());
        ImGui::Text("GPU Memory Utilisation: %u%%", gpuMonitor.GetMemoryUtilisation());
    }
    else
    {
        ImGui::Text("GPU Utilisation: N/A");
        ImGui::TextWrapped("GPU status: %s", gpuMonitor.GetStatus().c_str());
    }

    ImGui::End();

    // Render ImGui
    ImGui::Render();

    int width, height;
    glfwGetFramebufferSize(m_PerformanceWindow, &width, &height);

    glViewport(0, 0, width, height);

    glClearColor(0.12f, 0.12f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(m_PerformanceWindow);

    // Restore main OpenGL context
    glfwMakeContextCurrent(m_mainWindow);
}

bool PerformanceMonitor::ShouldClose() const
{
    return glfwWindowShouldClose(m_PerformanceWindow);
}

void PerformanceMonitor::Shutdown()
{
    if (m_PerformanceWindow == nullptr)
        return;

    glfwMakeContextCurrent(m_PerformanceWindow);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();

    ImGui::DestroyContext();

    glfwDestroyWindow(m_PerformanceWindow);

    m_PerformanceWindow = nullptr;
    m_mainWindow = nullptr;
}