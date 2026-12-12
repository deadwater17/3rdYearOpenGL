#pragma once

#include <GLFW/glfw3.h>


class PerformanceMonitor
{
public:
    bool Initialise(GLFWwindow* mainWindow);

    void Render(double fps, double frameTime);

    bool ShouldClose() const;

    void Shutdown();

private:
    GLFWwindow* m_PerformanceWindow = nullptr;
    GLFWwindow* m_mainWindow = nullptr;
};
