#pragma once
#include "ghostrider_config.h"
#include "ghostrider_mods.h"
#include "ghostrider_upscalers.h"

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

class PS2Runtime;

namespace ghostrider
{
    struct LauncherUiState
    {
        PS2Runtime *runtime = nullptr;
        std::filesystem::path dataDir;
        std::filesystem::path gameDir;
        std::filesystem::path settingsPath;
        Settings *settings = nullptr;
        std::vector<ModInfo> *mods = nullptr;
        UpscalerInfo upscalers;
        std::function<void()> rescanMods;
        std::function<void()> saveNow;
        bool menuOpen = false;
    };

    void launcherUiInit(PS2Runtime &runtime, void *userData);
    void launcherUiDraw(PS2Runtime &runtime, void *userData);
    void launcherUiShutdown(PS2Runtime &runtime, void *userData);
}
