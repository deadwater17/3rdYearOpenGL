#include "performance_monitor.h"


bool PerformanceMonitor::Initialise(GLFWwindow* mainWindow)
{
    m_mainWindow = mainWindow;

    // Create a second GLFW window sharing the main context
    m_PerformanceWindow = glfwCreateWindow(
        550,
        500,
        "Performance Monitor",
        nullptr,
        mainWindow
    );

    if (m_PerformanceWindow == nullptr)
        return false;

    glfwMakeContextCurrent(m_PerformanceWindow);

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


void PerformanceMonitor::Render(
    double fps,
    double frameTime,
    const GPUMonitor& gpuMonitor)
{
    // Switch to monitor context
    glfwMakeContextCurrent(m_PerformanceWindow);

    // Start ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Shader names
    const char* shaderNames[] =
    {
        "Default",
        "Blinn-Phong",
        "Disney Principled",
        "Cook-Torrance"
    };

    const int shaderCount = 4;

    // Performance interface
    ImGui::Begin("Performance Statistics");

    ImGui::Text("FPS: %.1f", fps);
    ImGui::Text("Frame Time: %.2f ms", frameTime);

    ImGui::Separator();

    ImGui::Text("GPU Statistics");

    if (gpuMonitor.IsAvailable())
    {
        ImGui::Text("GPU: %s",
            gpuMonitor.GetGPUName().c_str());

        ImGui::Text("GPU Utilisation: %u%%",
            gpuMonitor.GetGPUUtilisation());

        ImGui::Text("GPU Memory Utilisation: %u%%",
            gpuMonitor.GetMemoryUtilisation());
    }
    else
    {
        ImGui::Text("GPU Utilisation: N/A");

        ImGui::TextWrapped("GPU status: %s",
            gpuMonitor.GetStatus().c_str());
    }

    // Performance settings
    ImGui::Separator();

    ImGui::Text("Performance Settings");

    ImGui::Text("Lighting Model:");

    if (ImGui::ArrowButton("##PreviousShader", ImGuiDir_Left))
    {
        m_selectedShader--;

        if (m_selectedShader < 0)
            m_selectedShader = shaderCount - 1;
    }

    ImGui::SameLine();

    // Currently selected shader
    ImGui::Text("%s", shaderNames[m_selectedShader]);

    ImGui::SameLine();

    if (ImGui::ArrowButton("##NextShader", ImGuiDir_Right))
    {
        m_selectedShader++;

        if (m_selectedShader >= shaderCount)
            m_selectedShader = 0;
    }

    //ImGui::End();

    // Sun / time of day
    ImGui::Separator();

    ImGui::Text("Sun (Time of Day)");

    ImGui::SliderFloat("Light Height", &m_lightHeight, -3.0f, 10.0f);

    ImGui::End();

    // Render ImGui
    ImGui::Render();

    int width, height;

    glfwGetFramebufferSize(
        m_PerformanceWindow,
        &width,
        &height
    );

    glViewport(0, 0, width, height);

    glClearColor(0.12f, 0.12f, 0.12f, 1.0f);

    glClear(GL_COLOR_BUFFER_BIT);

    ImGui_ImplOpenGL3_RenderDrawData(
        ImGui::GetDrawData()
    );

    glfwSwapBuffers(m_PerformanceWindow);

    // Restore main OpenGL context
    glfwMakeContextCurrent(m_mainWindow);
}

int PerformanceMonitor::GetSelectedShaderIndex() const
{
    return m_selectedShader;
}

float PerformanceMonitor::GetLightHeight() const
{
    return m_lightHeight;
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