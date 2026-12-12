#include "frame_timer.h"

FrameTimer::FrameTimer()
{}

void FrameTimer::Start()
{
    m_start = std::chrono::steady_clock::now();
}

void FrameTimer::Stop()
{
    auto end = std::chrono::steady_clock::now();

    std::chrono::duration<double, std::milli> elapsed =
        end - m_start;

    m_frameTime = elapsed.count();
}

double FrameTimer::GetFrameTime() const
{
    return m_frameTime;
}