#include "performance_data.h"

#include <iomanip>

PerformanceData::~PerformanceData()
{
    StopRecording();
}

bool PerformanceData::StartRecording(const std::string& filename, const std::string& lightingModel)
{
    StopRecording();

    m_csvFile.open(filename, std::ios::out | std::ios::trunc);

    if (!m_csvFile.is_open())
        return false;

    m_lightingModel = lightingModel;

    // CSV column headings
    m_csvFile
        << "Timestamp (s),"
        << "Lighting Model,"
        << "FPS,"
        << "Frame Time (ms),"
        << "GPU Utilisation (%),"
        << "GPU Memory Utilisation (%)\n";

    m_startTime = Clock::now();
    m_lastSampleTime = m_startTime;

    m_totalFrameTime = 0.0;
    m_elapsedTime = 0.0;
    m_frameCount = 0;

    m_isRecording = true;

    return true;
}

void PerformanceData::SetLightingModel(const std::string& lightingModel)
{
    m_lightingModel = lightingModel;
}

void PerformanceData::RecordFrame(double fps, double frameTime, const GPUMonitor& gpuMonitor)
{
    if (!m_isRecording)
        return;

    const auto now = Clock::now();

    const double interval =
        std::chrono::duration<double>(now - m_lastSampleTime).count();

    if (interval < 1.0)
        return;

    m_elapsedTime =
        std::chrono::duration<double>(now - m_startTime).count();

    m_csvFile << std::fixed << std::setprecision(3);

    m_csvFile << m_elapsedTime << ","
        << m_lightingModel << ","
        << fps << ","
        << frameTime << ",";

    if (gpuMonitor.IsAvailable())
    {
        m_csvFile << gpuMonitor.GetGPUUtilisation() << ","
            << gpuMonitor.GetMemoryUtilisation();
    }

    m_csvFile << "\n";

    m_csvFile.flush();

    m_lastSampleTime = now;
}

void PerformanceData::StopRecording()
{
    if (m_csvFile.is_open())
    {
        m_csvFile.close();
    }

    m_isRecording = false;
}

bool PerformanceData::IsRecording() const
{
    return m_isRecording;
}
