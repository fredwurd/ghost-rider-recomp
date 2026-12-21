#pragma once
#include <string>

namespace ghostrider
{
    struct UpscalerInfo
    {
        std::string gpuName;
        std::string gpuVendor;
        unsigned int vendorId = 0;
        bool fsr4DllsFound = false;
        bool dlssDllFound = false;
        std::string fsr4Status;
        std::string dlss5Status;
        std::string spatialStatus;
    };

    UpscalerInfo detectUpscalers();
}
