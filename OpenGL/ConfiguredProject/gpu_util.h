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
    void* m_library = nullptr;
    void* m_device = nullptr;

    void* m_nvmlInit = nullptr;
    void* m_nvmlShutdown = nullptr;
    void* m_nvmlDeviceGetCount = nullptr;
    void* m_nvmlDeviceGetHandleByIndex = nullptr;
    void* m_nvmlDeviceGetName = nullptr;
    void* m_nvmlDeviceGetUtilizationRates = nullptr;

    bool m_nvmlInitialised = false;
    bool m_available = false;
    bool m_hasSample = false;

    unsigned int m_gpuUtilisation = 0;
    unsigned int m_memoryUtilisation = 0;

    std::string m_gpuName;
    std::string m_status = "Not initialised";

    long long m_lastUpdateMilliseconds = 0;
};
