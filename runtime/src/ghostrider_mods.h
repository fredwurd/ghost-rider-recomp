#pragma once
#include <filesystem>
#include <string>
#include <vector>

class PS2Runtime;

namespace ghostrider
{
    struct ModInfo
    {
        std::string id;
        std::string name;
        std::string version;
        std::string author;
        std::string description;
        std::filesystem::path root;
        bool enabled = false;
    };

    std::vector<ModInfo> scanMods(const std::filesystem::path &modsDir, const std::string &enabledCsv);
    std::string enabledModsCsv(const std::vector<ModInfo> &mods);
    bool isModEnabled(const std::string &enabledCsv, const std::string &id);
    std::string toggleModInCsv(const std::string &enabledCsv, const std::string &id, bool enabled);
    void applyModOverlays(PS2Runtime &runtime, const std::filesystem::path &modsDir, const std::vector<ModInfo> &mods);
}
