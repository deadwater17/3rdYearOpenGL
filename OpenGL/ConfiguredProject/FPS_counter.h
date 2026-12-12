#pragma once
#include <chrono>

class FPSCounter
{
private:
    int m_frameCount = 0;
    double m_fps = 0.0;

    std::chrono::steady_clock::time_point m_previousTime;

public:
    FPSCounter();

    void Update();

    double GetFPS() const;
};

