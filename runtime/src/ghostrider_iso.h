#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>

namespace ghostrider
{
    struct IsoExtractResult
    {
        bool ok = false;
        bool wrongInput = false; // player picked something that is not a Ghost Rider (USA) disc
        std::string error;
        uint64_t files = 0;
        uint64_t bytes = 0;
    };

    using IsoProgressCallback = std::function<void(float progress, const std::string &message)>;

    // Reads an ISO9660 image (2048-byte sectors) and copies every file to outDir.
    // The image is only read; nothing is changed in the source file.
    IsoExtractResult extractGhostRiderIso(const std::filesystem::path &isoPath,
                                          const std::filesystem::path &outDir,
                                          const IsoProgressCallback &progress);
}
