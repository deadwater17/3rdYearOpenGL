#include "FPS_counter.h"

FPSCounter::FPSCounter()
{
    m_previousTime = std::chrono::steady_clock::now();
}

void FPSCounter::Update()
{
    m_frameCount++;

    auto currentTime = std::chrono::steady_clock::now();

    double elapsedTime = std::chrono::duration<double>(
        currentTime - m_previousTime
    ).count();

    if (elapsedTime >= 0.25)
    {
        m_fps = m_frameCount / elapsedTime;

        m_frameCount = 0;
        m_previousTime = currentTime;
    }
}

double FPSCounter::GetFPS() const
{
    return m_fps;
}
