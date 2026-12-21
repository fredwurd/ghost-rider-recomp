#pragma once
#include <filesystem>

namespace ghostrider
{
    // Runs non-GUI checks for settings, mods, cheats, achievements and the ISO extractor.
    bool runSelfTests(const std::filesystem::path &dataDir);
}
