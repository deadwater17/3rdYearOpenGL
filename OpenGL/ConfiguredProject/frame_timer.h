#pragma once
#include <chrono>

class FrameTimer
{
public:
    FrameTimer();

    void Start();
    void Stop();

    void Update();

    double GetFrameTime() const;

private:
    std::chrono::steady_clock::time_point m_start;
    double m_frameTime = 0.0;
};