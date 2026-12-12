#include "gpu_util.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#endif

namespace
{
#ifdef _WIN32
    using NvmlReturn = int;
    using NvmlDevice = struct nvmlDevice_st*;

    struct NvmlUtilization
    {
        unsigned int gpu;
        unsigned int memory;
    };

    using NvmlInitFn = NvmlReturn(__cdecl*)();
    using NvmlShutdownFn = NvmlReturn(__cdecl*)();
    using NvmlDeviceGetCountFn = NvmlReturn(__cdecl*)(unsigned int* deviceCount);
    using NvmlDeviceGetHandleByIndexFn = NvmlReturn(__cdecl*)(unsigned int index, NvmlDevice* device);
    using NvmlDeviceGetNameFn = NvmlReturn(__cdecl*)(NvmlDevice device, char* name, unsigned int length);
    using NvmlDeviceGetUtilizationRatesFn = NvmlReturn(__cdecl*)(NvmlDevice device, NvmlUtilization* utilization);

    std::string ToLower(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }

    bool NamesMatch(const std::string& openGLName, const std::string& nvmlName)
    {
        const std::string gl = ToLower(openGLName);
        const std::string nvml = ToLower(nvmlName);

        return !gl.empty() && !nvml.empty() &&
            (gl.find(nvml) != std::string::npos || nvml.find(gl) != std::string::npos);
    }
#endif
}

GPUMonitor::~GPUMonitor()
{
    Shutdown();
}

bool GPUMonitor::Initialise(const char* openGLVendor, const char* openGLRenderer)
{
    Shutdown();

#ifdef _WIN32
    const std::string vendor = openGLVendor ? openGLVendor : "";
    const std::string renderer = openGLRenderer ? openGLRenderer : "";

    if (ToLower(vendor).find("nvidia") == std::string::npos)
    {
        m_status = "Active OpenGL GPU is not NVIDIA; NVML unavailable";
        return false;
    }

    // nvml.dll is installed with the NVIDIA display driver.
    HMODULE library = LoadLibraryA("nvml.dll");
    if (library == nullptr)
    {
        m_status = "Could not load nvml.dll; check NVIDIA driver installation";
        return false;
    }
    m_library = library;

    m_nvmlInit = reinterpret_cast<void*>(GetProcAddress(library, "nvmlInit_v2"));
    m_nvmlShutdown = reinterpret_cast<void*>(GetProcAddress(library, "nvmlShutdown"));
    m_nvmlDeviceGetCount = reinterpret_cast<void*>(GetProcAddress(library, "nvmlDeviceGetCount_v2"));
    m_nvmlDeviceGetHandleByIndex = reinterpret_cast<void*>(GetProcAddress(library, "nvmlDeviceGetHandleByIndex_v2"));
    m_nvmlDeviceGetName = reinterpret_cast<void*>(GetProcAddress(library, "nvmlDeviceGetName"));
    m_nvmlDeviceGetUtilizationRates = reinterpret_cast<void*>(GetProcAddress(library, "nvmlDeviceGetUtilizationRates"));

    if (!m_nvmlInit || !m_nvmlShutdown || !m_nvmlDeviceGetCount ||
        !m_nvmlDeviceGetHandleByIndex || !m_nvmlDeviceGetName ||
        !m_nvmlDeviceGetUtilizationRates)
    {
        m_status = "nvml.dll is missing one or more required NVML functions";
        Shutdown();
        return false;
    }

    const auto init = reinterpret_cast<NvmlInitFn>(m_nvmlInit);
    if (init() != 0)
    {
        m_status = "NVML initialisation failed";
        Shutdown();
        return false;
    }
    m_nvmlInitialised = true;

    unsigned int deviceCount = 0;
    const auto getCount = reinterpret_cast<NvmlDeviceGetCountFn>(m_nvmlDeviceGetCount);
    if (getCount(&deviceCount) != 0 || deviceCount == 0)
    {
        m_status = "NVML did not find an accessible NVIDIA GPU";
        Shutdown();
        return false;
    }

    const auto getHandle = reinterpret_cast<NvmlDeviceGetHandleByIndexFn>(m_nvmlDeviceGetHandleByIndex);
    const auto getName = reinterpret_cast<NvmlDeviceGetNameFn>(m_nvmlDeviceGetName);

    NvmlDevice matchedDevice = nullptr;
    std::string matchedName;

    // Match the OpenGL renderer to the NVML device name. This avoids assuming
    // that NVML device index 0 is the GPU used by the OpenGL context.
    for (unsigned int i = 0; i < deviceCount; ++i)
    {
        NvmlDevice candidate = nullptr;
        if (getHandle(i, &candidate) != 0 || candidate == nullptr)
            continue;

        char name[128] = {};
        if (getName(candidate, name, static_cast<unsigned int>(sizeof(name))) != 0)
            continue;

        if (NamesMatch(renderer, name))
        {
            matchedDevice = candidate;
            matchedName = name;
            break;
        }
    }

    // If the machine exposes exactly one NVIDIA GPU, it is unambiguous.
    if (matchedDevice == nullptr && deviceCount == 1)
    {
        if (getHandle(0, &matchedDevice) == 0 && matchedDevice != nullptr)
        {
            char name[128] = {};
            if (getName(matchedDevice, name, static_cast<unsigned int>(sizeof(name))) == 0)
                matchedName = name;
        }
    }

    if (matchedDevice == nullptr)
    {
        m_status = "Could not match the OpenGL renderer to an NVML GPU";
        Shutdown();
        return false;
    }

    m_device = matchedDevice;
    m_gpuName = matchedName.empty() ? renderer : matchedName;
    m_available = true;
    m_status = "Connected to NVIDIA NVML";
    m_hasSample = false;

    // Get an initial reading immediately.
    Update();
    return true;
#else
    (void)openGLVendor;
    (void)openGLRenderer;
    m_status = "NVML monitoring is currently implemented for Windows only";
    return false;
#endif
}

bool GPUMonitor::Update()
{
#ifdef _WIN32
    if (!m_available || m_device == nullptr)
        return false;

    using Clock = std::chrono::steady_clock;
    const auto now = Clock::now();
    const auto nowMilliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();

    if (m_hasSample && nowMilliseconds - m_lastUpdateMilliseconds < 500)
        return true;

    NvmlUtilization utilization{};
    const auto getUtilization = reinterpret_cast<NvmlDeviceGetUtilizationRatesFn>(
        m_nvmlDeviceGetUtilizationRates);

    if (getUtilization(static_cast<NvmlDevice>(m_device), &utilization) != 0)
    {
        m_status = "NVML could not retrieve GPU utilisation";
        return false;
    }

    m_gpuUtilisation = utilization.gpu;
    m_memoryUtilisation = utilization.memory;
    m_lastUpdateMilliseconds = nowMilliseconds;
    m_hasSample = true;
    m_status = "Connected to NVIDIA NVML";
    return true;
#else
    return false;
#endif
}

void GPUMonitor::Shutdown()
{
#ifdef _WIN32
    if (m_nvmlInitialised && m_nvmlShutdown != nullptr)
    {
        const auto shutdown = reinterpret_cast<NvmlShutdownFn>(m_nvmlShutdown);
        shutdown();
    }

    if (m_library != nullptr)
        FreeLibrary(static_cast<HMODULE>(m_library));
#endif

    m_library = nullptr;
    m_device = nullptr;
    m_nvmlInit = nullptr;
    m_nvmlShutdown = nullptr;
    m_nvmlDeviceGetCount = nullptr;
    m_nvmlDeviceGetHandleByIndex = nullptr;
    m_nvmlDeviceGetName = nullptr;
    m_nvmlDeviceGetUtilizationRates = nullptr;
    m_nvmlInitialised = false;
    m_available = false;
    m_hasSample = false;
}

bool GPUMonitor::IsAvailable() const
{
    return m_available && m_hasSample;
}

const std::string& GPUMonitor::GetGPUName() const
{
    return m_gpuName;
}

const std::string& GPUMonitor::GetStatus() const
{
    return m_status;
}

unsigned int GPUMonitor::GetGPUUtilisation() const
{
    return m_gpuUtilisation;
}

unsigned int GPUMonitor::GetMemoryUtilisation() const
{
    return m_memoryUtilisation;
}
