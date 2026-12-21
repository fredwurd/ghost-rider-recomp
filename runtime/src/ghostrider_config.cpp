#include "ghostrider_config.h"
#include "ghostrider_cheats.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

namespace ghostrider
{
    bool Settings::hasCheatEnabled() const
    {
        return cheatInfiniteHealth || cheatInfiniteSpirit || cheatMaxLinkCharge ||
               cheatInfiniteSouls || cheatExtraSouls || cheatQuickMaxSouls ||
               cheatUnlockAllCheats || cheatUnlockComics || cheatUnlockMovies ||
               cheatUnlockGallery || cheatMaxSpecials || cheatMaxMoves;
    }

    void Settings::clamp()
    {
        if (width < 640) width = 640;
        if (width > 7680) width = 7680;
        if (height < 360) height = 360;
        if (height > 4320) height = 4320;
        if (fpsLimit != 30 && fpsLimit != 60 && fpsLimit != 120 && fpsLimit != 144) fpsLimit = 60;
        aspectMode = std::clamp(aspectMode, 0, 3);
        scaler = std::clamp(scaler, 0, 2);
        sharpness = std::clamp(sharpness, 0.0f, 1.0f);
        padLayout = std::clamp(padLayout, 0, 1);
        padDeadzone = std::clamp(padDeadzone, 0, 40);
        padSensitivity = std::clamp(padSensitivity, 50, 200);
        lastTab = std::clamp(lastTab, 0, 7);
    }

    namespace
    {
        std::string trim(const std::string &in)
        {
            const size_t begin = in.find_first_not_of(" \t\r\n");
            if (begin == std::string::npos)
                return {};
            const size_t end = in.find_last_not_of(" \t\r\n");
            return in.substr(begin, end - begin + 1);
        }

        bool parseBool(const std::string &value, bool fallback)
        {
            if (value == "1" || value == "true" || value == "True" || value == "yes" || value == "on")
                return true;
            if (value == "0" || value == "false" || value == "False" || value == "no" || value == "off")
                return false;
            return fallback;
        }

        int parseInt(const std::string &value, int fallback)
        {
            char *end = nullptr;
            const long parsed = std::strtol(value.c_str(), &end, 10);
            if (end == value.c_str())
                return fallback;
            return static_cast<int>(parsed);
        }

        float parseFloat(const std::string &value, float fallback)
        {
            char *end = nullptr;
            const float parsed = std::strtof(value.c_str(), &end);
            if (end == value.c_str())
                return fallback;
            return parsed;
        }
    }

    bool loadSettings(const std::filesystem::path &path, Settings &settings)
    {
        std::ifstream file(path);
        if (!file)
        {
            settings.clamp();
            return false;
        }
        std::string line;
        while (std::getline(file, line))
        {
            const std::string stripped = trim(line);
            if (stripped.empty() || stripped[0] == '#' || stripped[0] == ';' || stripped[0] == '[')
                continue;
            const size_t eq = stripped.find('=');
            if (eq == std::string::npos)
                continue;
            const std::string key = trim(stripped.substr(0, eq));
            const std::string value = trim(stripped.substr(eq + 1));

            if (key == "width") settings.width = parseInt(value, settings.width);
            else if (key == "height") settings.height = parseInt(value, settings.height);
            else if (key == "fullscreen") settings.fullscreen = parseBool(value, settings.fullscreen);
            else if (key == "vsync") settings.vsync = parseBool(value, settings.vsync);
            else if (key == "fps_limit") settings.fpsLimit = parseInt(value, settings.fpsLimit);
            else if (key == "aspect") settings.aspectMode = parseInt(value, settings.aspectMode);
            else if (key == "scaler") settings.scaler = parseInt(value, settings.scaler);
            else if (key == "upscaler") settings.scaler = parseInt(value, settings.scaler);
            else if (key == "sharpness") settings.sharpness = parseFloat(value, settings.sharpness);
            else if (key == "pad_layout") settings.padLayout = parseInt(value, settings.padLayout);
            else if (key == "pad_deadzone") settings.padDeadzone = parseInt(value, settings.padDeadzone);
            else if (key == "pad_sensitivity") settings.padSensitivity = parseInt(value, settings.padSensitivity);
            else if (key == "pad_invert_y") settings.padInvertY = parseBool(value, settings.padInvertY);
            else if (key == "last_tab") settings.lastTab = parseInt(value, settings.lastTab);
            else if (key == "mods_enabled") settings.modsEnabled = value;
            else if (key == "cheat_infinite_health") settings.cheatInfiniteHealth = parseBool(value, settings.cheatInfiniteHealth);
            else if (key == "cheat_infinite_spirit") settings.cheatInfiniteSpirit = parseBool(value, settings.cheatInfiniteSpirit);
            else if (key == "cheat_max_link_charge") settings.cheatMaxLinkCharge = parseBool(value, settings.cheatMaxLinkCharge);
            else if (key == "cheat_infinite_souls") settings.cheatInfiniteSouls = parseBool(value, settings.cheatInfiniteSouls);
            else if (key == "cheat_extra_souls") settings.cheatExtraSouls = parseBool(value, settings.cheatExtraSouls);
            else if (key == "cheat_quick_max_souls") settings.cheatQuickMaxSouls = parseBool(value, settings.cheatQuickMaxSouls);
            else if (key == "cheat_unlock_all") settings.cheatUnlockAllCheats = parseBool(value, settings.cheatUnlockAllCheats);
            else if (key == "cheat_unlock_comics") settings.cheatUnlockComics = parseBool(value, settings.cheatUnlockComics);
            else if (key == "cheat_unlock_movies") settings.cheatUnlockMovies = parseBool(value, settings.cheatUnlockMovies);
            else if (key == "cheat_unlock_gallery") settings.cheatUnlockGallery = parseBool(value, settings.cheatUnlockGallery);
            else if (key == "cheat_max_specials") settings.cheatMaxSpecials = parseBool(value, settings.cheatMaxSpecials);
            else if (key == "cheat_max_moves") settings.cheatMaxMoves = parseBool(value, settings.cheatMaxMoves);
        }
        settings.clamp();
        applyCheatSettings(settings);
        return true;
    }

    bool saveSettings(const std::filesystem::path &path, const Settings &settingsIn)
    {
        Settings settings = settingsIn;
        settings.clamp();
        std::error_code ec;
        if (path.has_parent_path())
            std::filesystem::create_directories(path.parent_path(), ec);
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file)
            return false;
        auto b = [](bool v) { return v ? "1" : "0"; };
        file << "width=" << settings.width << "\n";
        file << "height=" << settings.height << "\n";
        file << "fullscreen=" << b(settings.fullscreen) << "\n";
        file << "vsync=" << b(settings.vsync) << "\n";
        file << "fps_limit=" << settings.fpsLimit << "\n";
        file << "aspect=" << settings.aspectMode << "\n";
        file << "scaler=" << settings.scaler << "\n";
        file << "sharpness=" << settings.sharpness << "\n";
        file << "pad_layout=" << settings.padLayout << "\n";
        file << "pad_deadzone=" << settings.padDeadzone << "\n";
        file << "pad_sensitivity=" << settings.padSensitivity << "\n";
        file << "pad_invert_y=" << b(settings.padInvertY) << "\n";
        file << "last_tab=" << settings.lastTab << "\n";
        file << "mods_enabled=" << settings.modsEnabled << "\n";
        file << "cheat_infinite_health=" << b(settings.cheatInfiniteHealth) << "\n";
        file << "cheat_infinite_spirit=" << b(settings.cheatInfiniteSpirit) << "\n";
        file << "cheat_max_link_charge=" << b(settings.cheatMaxLinkCharge) << "\n";
        file << "cheat_infinite_souls=" << b(settings.cheatInfiniteSouls) << "\n";
        file << "cheat_extra_souls=" << b(settings.cheatExtraSouls) << "\n";
        file << "cheat_quick_max_souls=" << b(settings.cheatQuickMaxSouls) << "\n";
        file << "cheat_unlock_all=" << b(settings.cheatUnlockAllCheats) << "\n";
        file << "cheat_unlock_comics=" << b(settings.cheatUnlockComics) << "\n";
        file << "cheat_unlock_movies=" << b(settings.cheatUnlockMovies) << "\n";
        file << "cheat_unlock_gallery=" << b(settings.cheatUnlockGallery) << "\n";
        file << "cheat_max_specials=" << b(settings.cheatMaxSpecials) << "\n";
        file << "cheat_max_moves=" << b(settings.cheatMaxMoves) << "\n";
        return static_cast<bool>(file);
    }

    void applyCheatSettings(const Settings &s)
    {
        g_cheatInfiniteHealth.store(s.cheatInfiniteHealth, std::memory_order_relaxed);
        g_cheatInfiniteSpirit.store(s.cheatInfiniteSpirit, std::memory_order_relaxed);
        g_cheatMaxLinkCharge.store(s.cheatMaxLinkCharge, std::memory_order_relaxed);
        g_cheatInfiniteSouls.store(s.cheatInfiniteSouls, std::memory_order_relaxed);
        g_cheatExtraSouls.store(s.cheatExtraSouls, std::memory_order_relaxed);
        g_cheatQuickMaxSouls.store(s.cheatQuickMaxSouls, std::memory_order_relaxed);
        g_cheatUnlockAllCheats.store(s.cheatUnlockAllCheats, std::memory_order_relaxed);
        g_cheatUnlockComics.store(s.cheatUnlockComics, std::memory_order_relaxed);
        g_cheatUnlockMovies.store(s.cheatUnlockMovies, std::memory_order_relaxed);
        g_cheatUnlockGallery.store(s.cheatUnlockGallery, std::memory_order_relaxed);
        g_cheatMaxSpecials.store(s.cheatMaxSpecials, std::memory_order_relaxed);
        g_cheatMaxMoves.store(s.cheatMaxMoves, std::memory_order_relaxed);
    }

    void syncCheatSettingsFromAtoms(Settings &s)
    {
        s.cheatInfiniteHealth = g_cheatInfiniteHealth.load(std::memory_order_relaxed);
        s.cheatInfiniteSpirit = g_cheatInfiniteSpirit.load(std::memory_order_relaxed);
        s.cheatMaxLinkCharge = g_cheatMaxLinkCharge.load(std::memory_order_relaxed);
        s.cheatInfiniteSouls = g_cheatInfiniteSouls.load(std::memory_order_relaxed);
        s.cheatExtraSouls = g_cheatExtraSouls.load(std::memory_order_relaxed);
        s.cheatQuickMaxSouls = g_cheatQuickMaxSouls.load(std::memory_order_relaxed);
        s.cheatUnlockAllCheats = g_cheatUnlockAllCheats.load(std::memory_order_relaxed);
        s.cheatUnlockComics = g_cheatUnlockComics.load(std::memory_order_relaxed);
        s.cheatUnlockMovies = g_cheatUnlockMovies.load(std::memory_order_relaxed);
        s.cheatUnlockGallery = g_cheatUnlockGallery.load(std::memory_order_relaxed);
        s.cheatMaxSpecials = g_cheatMaxSpecials.load(std::memory_order_relaxed);
        s.cheatMaxMoves = g_cheatMaxMoves.load(std::memory_order_relaxed);
    }
}
