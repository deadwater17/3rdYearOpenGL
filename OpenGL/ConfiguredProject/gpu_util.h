#pragma once
#include <string>

class GPUMonitor
{
public:
    GPUMonitor() = default;
    ~GPUMonitor();

    GPUMonitor(const GPUMonitor&) = delete;
    GPUMonitor& operator=(const GPUMonitor&) = delete;

    bool Initialise(const char* openGLVendor, const char* openGLRenderer);

    bool Update();

    void Shutdown();

    bool IsAvailable() const;
    const std::string& GetGPUName() const;
    const std::string& GetStatus() const;
    unsigned int GetGPUUtilisation() const;
    unsigned int GetMemoryUtilisation() const;

private:
    void* m_library;
    void* m_device;

    void* m_nvmlInit;
    void* m_nvmlShutdown;
    void* m_nvmlDeviceGetCount;
    void* m_nvmlDeviceGetHandleByIndex;
    void* m_nvmlDeviceGetName;
    void* m_nvmlDeviceGetUtilizationRates;

    bool m_nvmlInitialised = false;
    bool m_available = false;
    bool m_hasSample = false;

    unsigned int m_gpuUtilisation = 0;
    unsigned int m_memoryUtilisation = 0;

    std::string m_gpuName;
    std::string m_status = "Not initialised";

    long long m_lastUpdateMilliseconds = 0;
};
