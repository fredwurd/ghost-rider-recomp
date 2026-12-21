#include "ghostrider_upscalers.h"

#include <filesystem>
#include <sstream>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi.h>
#endif

namespace ghostrider
{
    namespace
    {
        bool fileExistsAnywhere(const std::filesystem::path &dir, const wchar_t *name)
        {
            std::error_code ec;
            return std::filesystem::is_regular_file(dir / name, ec);
        }

        bool programFileExists(const wchar_t *name)
        {
            wchar_t exePath[MAX_PATH]{};
            const DWORD len = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
            std::filesystem::path exeDir;
            if (len > 0 && len < MAX_PATH)
                exeDir = std::filesystem::path(exePath).parent_path();
            if (!exeDir.empty() && fileExistsAnywhere(exeDir, name))
                return true;
            wchar_t systemDir[MAX_PATH]{};
            const UINT sysLen = GetSystemDirectoryW(systemDir, MAX_PATH);
            if (sysLen > 0 && sysLen < MAX_PATH)
            {
                if (fileExistsAnywhere(std::filesystem::path(systemDir), name))
                    return true;
            }
            return false;
        }
    }

    UpscalerInfo detectUpscalers()
    {
        UpscalerInfo info;
        info.gpuName = "Unknown GPU";
        info.gpuVendor = "Unknown";

#if defined(_WIN32)
        IDXGIFactory1 *factory = nullptr;
        if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void **>(&factory))) && factory)
        {
            IDXGIAdapter1 *adapter = nullptr;
            if (SUCCEEDED(factory->EnumAdapters1(0, &adapter)) && adapter)
            {
                DXGI_ADAPTER_DESC1 desc{};
                if (SUCCEEDED(adapter->GetDesc1(&desc)))
                {
                    char name[256]{};
                    const int written = WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, sizeof(name) - 1, nullptr, nullptr);
                    if (written > 0)
                        info.gpuName = name;
                    info.vendorId = desc.VendorId;
                    if (desc.VendorId == 0x1002)
                        info.gpuVendor = "AMD";
                    else if (desc.VendorId == 0x10DE)
                        info.gpuVendor = "NVIDIA";
                    else if (desc.VendorId == 0x8086)
                        info.gpuVendor = "Intel";
                    else
                    {
                        std::ostringstream ss;
                        ss << "PCI 0x" << std::hex << desc.VendorId;
                        info.gpuVendor = ss.str();
                    }
                }
                adapter->Release();
            }
            factory->Release();
        }
#endif

        info.fsr4DllsFound =
            programFileExists(L"amd_fidelityfx_upscaler_dx12.dll") ||
            programFileExists(L"amd_fidelityfx_upscaler_vk.dll") ||
            programFileExists(L"amd_fidelityfx_loader_dx12.dll") ||
            programFileExists(L"amd_fidelityfx_loader_vk.dll");
        info.dlssDllFound = programFileExists(L"nvngx_dlss.dll") || programFileExists(L"nvngx_dlssd.dll");

        if (info.vendorId == 0x1002)
        {
            if (info.fsr4DllsFound)
                info.fsr4Status = "Unavailable in this build: AMD FSR SDK files were found, but this runtime presents through OpenGL. FSR 4 needs a D3D12 or Vulkan present path.";
            else
                info.fsr4Status = "Unavailable in this build: needs a D3D12/Vulkan present path and the signed AMD FSR SDK 2.4 DLLs (amd_fidelityfx_upscaler_dx12.dll).";
        }
        else if (info.vendorId == 0x10DE)
        {
            info.fsr4Status = "Unavailable: FSR 4 requires an AMD Radeon RX 6000/7000/9000 GPU.";
        }
        else
        {
            info.fsr4Status = "Unavailable: FSR 4 requires an AMD Radeon RX 6000/7000/9000 GPU, the AMD FSR SDK 2.4 and a D3D12/Vulkan present path.";
        }

        {
            std::ostringstream ss;
            ss << "Unavailable: NVIDIA DLSS 5 is partner-only (no public SDK) and needs an NVIDIA RTX 50 GPU with D3D12/Vulkan.";
            if (info.vendorId != 0x10DE)
                ss << " Detected GPU: " << info.gpuName << ".";
            else if (info.dlssDllFound)
                ss << " DLSS DLL files were found, but the DLSS 5 SDK is not available to this project.";
            info.dlss5Status = ss.str();
        }

        info.spatialStatus = "Built-in OpenGL scaler: Nearest, Bilinear, or Bicubic + RCAS sharpening. This is a spatial filter, not FSR 4 or DLSS 5.";
        return info;
    }
}
