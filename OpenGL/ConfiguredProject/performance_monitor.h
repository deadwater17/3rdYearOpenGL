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

    int GetSelectedShaderIndex() const;
    float GetLightHeight() const;

private:
    GLFWwindow* m_PerformanceWindow;
    GLFWwindow* m_mainWindow;

    int m_selectedShader = 0;

    float m_lightHeight = 0.755f;
};
