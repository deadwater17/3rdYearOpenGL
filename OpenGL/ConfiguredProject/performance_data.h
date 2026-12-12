#pragma once

#include <fstream>
#include <string>
#include <chrono>
#include <iostream>

#include "gpu_util.h"

class PerformanceData
{
public:
    PerformanceData() = default;
    ~PerformanceData();

    bool StartRecording(const std::string& filename,
        const std::string& lightingModel);

    void SetLightingModel(const std::string& lightingModel);

    void RecordFrame(double fps, double frameTime,
        const GPUMonitor& gpuMonitor);

    void StopRecording();

    bool IsRecording() const;

private:
    std::ofstream m_csvFile;

    std::string m_lightingModel;

    using Clock = std::chrono::steady_clock;

    Clock::time_point m_startTime;
    Clock::time_point m_lastSampleTime;

    double m_totalFrameTime = 0.0;
    double m_elapsedTime = 0.0;

    unsigned int m_frameCount = 0;

    bool m_isRecording = false;
};
