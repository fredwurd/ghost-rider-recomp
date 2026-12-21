#pragma once
#include <filesystem>
#include <string>

namespace ghostrider
{
    struct Settings
    {
        int width = 1280;
        int height = 720;
        bool fullscreen = false;
        bool vsync = true;
        int fpsLimit = 60;
        int aspectMode = 1; // 0 = 4:3, 1 = 16:9 stretch, 2 = 16:9 crop, 3 = stretch to window
        int scaler = 1;     // 0 = nearest, 1 = bilinear, 2 = bicubic + RCAS sharpening
        float sharpness = 0.35f; // RCAS sharpness, 0.0 (max) .. 1.0 (soft)
        int padLayout = 0;  // 0 = position (bottom = Cross), 1 = Nintendo labels (A = Cross)
        int padDeadzone = 15; // percent
        int padSensitivity = 100; // percent
        bool padInvertY = false;
        int lastTab = 0;

        bool cheatInfiniteHealth = false;
        bool cheatInfiniteSpirit = false;
        bool cheatMaxLinkCharge = false;
        bool cheatInfiniteSouls = false;
        bool cheatExtraSouls = false;
        bool cheatQuickMaxSouls = false;
        bool cheatUnlockAllCheats = false;
        bool cheatUnlockComics = false;
        bool cheatUnlockMovies = false;
        bool cheatUnlockGallery = false;
        bool cheatMaxSpecials = false;
        bool cheatMaxMoves = false;

        std::string modsEnabled; // comma separated mod folder ids
        std::string lastRunStatus;

        bool hasCheatEnabled() const;
        void clamp();
    };

    bool loadSettings(const std::filesystem::path &path, Settings &settings);
    bool saveSettings(const std::filesystem::path &path, const Settings &settings);
    void applyCheatSettings(const Settings &settings);
    void syncCheatSettingsFromAtoms(Settings &settings);
}
