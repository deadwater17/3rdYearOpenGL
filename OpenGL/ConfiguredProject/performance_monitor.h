#pragma once
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

#include "gpu_util.h"

class PerformanceMonitor
{
public:
    bool Initialise(GLFWwindow* mainWindow);

    void Render(double fps, double frameTime, const GPUMonitor& gpuMonitor);

    bool ShouldClose() const;

    void Shutdown();

private:
    GLFWwindow* m_PerformanceWindow = nullptr;
    GLFWwindow* m_mainWindow = nullptr;
};
