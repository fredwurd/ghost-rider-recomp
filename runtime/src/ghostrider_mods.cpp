#include "ghostrider_mods.h"

#include "ps2_runtime.h"
#include "runtime/ps2_vfs.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

namespace ghostrider
{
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

        std::string lower(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        }

        // Small, forgiving extractor for the optional mod.json metadata. Full JSON
        // parsing is not needed: missing or odd fields just fall back to folder data.
        std::string jsonStringField(const std::string &text, const std::string &field)
        {
            const std::string needle = "\"" + field + "\"";
            size_t pos = text.find(needle);
            if (pos == std::string::npos)
                return {};
            pos = text.find(':', pos + needle.size());
            if (pos == std::string::npos)
                return {};
            ++pos;
            while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos])))
                ++pos;
            if (pos >= text.size() || text[pos] != '"')
                return {};
            ++pos;
            std::string out;
            while (pos < text.size() && text[pos] != '"')
            {
                if (text[pos] == '\\' && pos + 1 < text.size())
                {
                    ++pos;
                    if (text[pos] == 'n')
                        out.push_back('\n');
                    else
                        out.push_back(text[pos]);
                }
                else
                {
                    out.push_back(text[pos]);
                }
                ++pos;
            }
            return out;
        }

        std::vector<std::string> splitCsv(const std::string &csv)
        {
            std::vector<std::string> out;
            std::stringstream ss(csv);
            std::string item;
            while (std::getline(ss, item, ','))
            {
                item = trim(item);
                if (!item.empty())
                    out.push_back(item);
            }
            return out;
        }
    }

    bool isModEnabled(const std::string &enabledCsv, const std::string &id)
    {
        const auto items = splitCsv(enabledCsv);
        return std::find(items.begin(), items.end(), id) != items.end();
    }

    std::string enabledModsCsv(const std::vector<ModInfo> &mods)
    {
        std::string out;
        for (const auto &mod : mods)
        {
            if (!mod.enabled)
                continue;
            if (!out.empty())
                out += ",";
            out += mod.id;
        }
        return out;
    }

    std::string toggleModInCsv(const std::string &enabledCsv, const std::string &id, bool enabled)
    {
        auto items = splitCsv(enabledCsv);
        items.erase(std::remove(items.begin(), items.end(), id), items.end());
        if (enabled)
            items.push_back(id);
        std::string out;
        for (const auto &item : items)
        {
            if (!out.empty())
                out += ",";
            out += item;
        }
        return out;
    }

    std::vector<ModInfo> scanMods(const std::filesystem::path &modsDir, const std::string &enabledCsv)
    {
        std::vector<ModInfo> mods;
        std::error_code ec;
        if (!std::filesystem::is_directory(modsDir, ec))
            return mods;
        for (const auto &entry : std::filesystem::directory_iterator(modsDir, ec))
        {
            if (ec)
                break;
            if (!entry.is_directory(ec))
                continue;
            const std::string id = entry.path().filename().string();
            if (id.empty() || id[0] == '.')
                continue;
            ModInfo mod;
            mod.id = id;
            mod.name = id;
            mod.root = entry.path();
            mod.enabled = isModEnabled(enabledCsv, id);

            std::ifstream meta(entry.path() / "mod.json");
            if (meta)
            {
                std::stringstream buffer;
                buffer << meta.rdbuf();
                const std::string text = buffer.str();
                const std::string name = jsonStringField(text, "name");
                const std::string version = jsonStringField(text, "version");
                const std::string author = jsonStringField(text, "author");
                const std::string description = jsonStringField(text, "description");
                if (!name.empty()) mod.name = name;
                if (!version.empty()) mod.version = version;
                if (!author.empty()) mod.author = author;
                if (!description.empty()) mod.description = description;
            }
            mods.push_back(std::move(mod));
        }
        std::sort(mods.begin(), mods.end(), [](const ModInfo &a, const ModInfo &b) { return lower(a.name) < lower(b.name); });
        return mods;
    }

    void applyModOverlays(PS2Runtime &runtime, const std::filesystem::path &modsDir, const std::vector<ModInfo> &mods)
    {
        (void)modsDir;
        std::vector<std::filesystem::path> roots;
        for (const auto &mod : mods)
        {
            if (mod.enabled)
                roots.push_back(mod.root);
        }
        runtime.vfs().setOverlayRoots(std::move(roots));
    }
}
