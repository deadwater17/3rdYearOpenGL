#include "frame_counter.h"
#include <string>

FPSCounter::FPSCounter()
{
    m_previousTime = std::chrono::steady_clock::now();
}

void FPSCounter::Update(GLFWwindow* window)
{
    m_frameCount++;

    auto currentTime = std::chrono::steady_clock::now();

    double elapsedTime = std::chrono::duration<double>(
        currentTime - m_previousTime
    ).count();

    if (elapsedTime >= 1.0)
    {
        m_fps = m_frameCount / elapsedTime;

        std::string windowTitle =
            "FPS: " + std::to_string(static_cast<int>(m_fps));

        glfwSetWindowTitle(window, windowTitle.c_str());

        m_frameCount = 0;
        m_previousTime = currentTime;
    }
}

double FPSCounter::GetFPS() const
{
    return m_fps;
}