#include "ghostrider_selftest.h"

#include "ghostrider_achievements.h"
#include "ghostrider_cheats.h"
#include "ghostrider_config.h"
#include "ghostrider_iso.h"
#include "ghostrider_mods.h"
#include "ghostrider_upscalers.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

namespace ghostrider
{
    extern std::atomic<bool> g_achFirstRide;
    extern std::atomic<bool> g_achHellsEdge;
    extern std::atomic<bool> g_achSpiritFull;
    extern std::atomic<bool> g_achLinkFull;
}

namespace
{
    int g_failures = 0;

    void check(bool condition, const std::string &name)
    {
        std::printf("[selftest] %s  %s\n", condition ? "PASS" : "FAIL", name.c_str());
        if (!condition)
            ++g_failures;
    }

    void resetCheatFlags()
    {
        using namespace ghostrider;
        g_cheatInfiniteHealth.store(false);
        g_cheatInfiniteSpirit.store(false);
        g_cheatMaxLinkCharge.store(false);
        g_cheatInfiniteSouls.store(false);
        g_cheatExtraSouls.store(false);
        g_cheatQuickMaxSouls.store(false);
        g_cheatUnlockAllCheats.store(false);
        g_cheatUnlockComics.store(false);
        g_cheatUnlockMovies.store(false);
        g_cheatUnlockGallery.store(false);
        g_cheatMaxSpecials.store(false);
        g_cheatMaxMoves.store(false);
        g_anyCheatEnabled.store(false);
    }

    uint32_t readU32(const std::vector<uint8_t> &ram, uint32_t offset)
    {
        uint32_t value = 0;
        if (static_cast<size_t>(offset) + 4u <= ram.size())
            std::memcpy(&value, ram.data() + offset, 4u);
        return value;
    }

    void writeU32(std::vector<uint8_t> &ram, uint32_t offset, uint32_t value)
    {
        if (static_cast<size_t>(offset) + 4u <= ram.size())
            std::memcpy(ram.data() + offset, &value, 4u);
    }

    void writeF32(std::vector<uint8_t> &ram, uint32_t offset, float value)
    {
        if (static_cast<size_t>(offset) + 4u <= ram.size())
            std::memcpy(ram.data() + offset, &value, 4u);
    }

    void putLe32(std::vector<uint8_t> &iso, size_t offset, uint32_t value)
    {
        iso[offset + 0] = static_cast<uint8_t>(value & 0xFFu);
        iso[offset + 1] = static_cast<uint8_t>((value >> 8) & 0xFFu);
        iso[offset + 2] = static_cast<uint8_t>((value >> 16) & 0xFFu);
        iso[offset + 3] = static_cast<uint8_t>((value >> 24) & 0xFFu);
    }

    void putBe32(std::vector<uint8_t> &iso, size_t offset, uint32_t value)
    {
        iso[offset + 0] = static_cast<uint8_t>((value >> 24) & 0xFFu);
        iso[offset + 1] = static_cast<uint8_t>((value >> 16) & 0xFFu);
        iso[offset + 2] = static_cast<uint8_t>((value >> 8) & 0xFFu);
        iso[offset + 3] = static_cast<uint8_t>(value & 0xFFu);
    }

    size_t writeDirRecord(std::vector<uint8_t> &iso, size_t offset, const std::string &name, uint32_t extent, uint32_t size, bool isDir, uint8_t specialName = 0xFFu)
    {
        std::string rawName;
        if (specialName != 0xFFu)
            rawName.push_back(static_cast<char>(specialName));
        else
            rawName = name;
        uint8_t len = static_cast<uint8_t>(33u + rawName.size());
        if ((len & 1u) != 0u)
            ++len;
        iso[offset + 0] = len;
        iso[offset + 1] = 0;
        putLe32(iso, offset + 2, extent);
        putBe32(iso, offset + 6, extent);
        putLe32(iso, offset + 10, size);
        putBe32(iso, offset + 14, size);
        // recording date: 7 zero bytes (offset 18..24)
        iso[offset + 25] = isDir ? 0x02u : 0x00u;
        iso[offset + 26] = 0;
        iso[offset + 27] = 0;
        putLe32(iso, offset + 28, 1);
        iso[offset + 32] = static_cast<uint8_t>(rawName.size());
        std::memcpy(iso.data() + offset + 33, rawName.data(), rawName.size());
        return len;
    }

    std::vector<uint8_t> buildTestIso(bool ghostRider)
    {
        constexpr size_t kSector = 2048;
        std::vector<uint8_t> iso(40 * kSector, 0u);
        // Primary Volume Descriptor at LBA 16.
        const size_t pvd = 16 * kSector;
        iso[pvd + 0] = 1;
        std::memcpy(iso.data() + pvd + 1, "CD001", 5);
        iso[pvd + 6] = 1;
        std::memcpy(iso.data() + pvd + 40, "GHOST_RIDER_TEST", 16);
        putLe32(iso, pvd + 80, 40);
        putBe32(iso, pvd + 84, 40);
        putLe32(iso, pvd + 128, 2048);
        putBe32(iso, pvd + 132, 2048);
        writeDirRecord(iso, pvd + 156, "", 20, 2048, true, 0x00u);

        // Root directory at LBA 20.
        size_t pos = 20 * kSector;
        pos += writeDirRecord(iso, pos, "", 20, 2048, true, 0x00u);
        pos += writeDirRecord(iso, pos, "", 20, 2048, true, 0x01u);
        pos += writeDirRecord(iso, pos, "SLUS_213.06;1", 21, 13, false);
        pos += writeDirRecord(iso, pos, "SYSTEM.CNF;1", 22, 19, false);
        if (ghostRider)
            pos += writeDirRecord(iso, pos, "GR.ARC;1", 23, 8, false);
        pos += writeDirRecord(iso, pos, "DATA", 24, 2048, true);

        std::memcpy(iso.data() + 21 * kSector, "ELF_PAYLOAD_1", 13);
        std::memcpy(iso.data() + 22 * kSector, "BOOT2=cdrom0:SLUS_2", 19);
        std::memcpy(iso.data() + 23 * kSector, "GRDATA12", 8);

        // DATA directory at LBA 24.
        pos = 24 * kSector;
        pos += writeDirRecord(iso, pos, "", 24, 2048, true, 0x00u);
        pos += writeDirRecord(iso, pos, "", 20, 2048, true, 0x01u);
        pos += writeDirRecord(iso, pos, "HELLO.TXT;1", 25, 5, false);
        std::memcpy(iso.data() + 25 * kSector, "HELLO", 5);
        return iso;
    }

    std::string readAll(const std::filesystem::path &path)
    {
        std::ifstream in(path, std::ios::binary);
        std::string out;
        char buf[256]{};
        while (in)
        {
            in.read(buf, sizeof(buf));
            out.append(buf, static_cast<size_t>(in.gcount()));
        }
        return out;
    }
}

namespace ghostrider
{
    bool runSelfTests(const std::filesystem::path &dataDir)
    {
        g_failures = 0;
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        std::filesystem::path tempRoot = std::filesystem::temp_directory_path() / ("ghostrider_selftest_" + std::to_string(stamp));
        std::error_code ec;
        std::filesystem::create_directories(tempRoot, ec);
        (void)dataDir;

        // 1. Settings round trip.
        {
            const std::filesystem::path settingsPath = tempRoot / "settings.ini";
            Settings a;
            a.width = 3840;
            a.height = 2160;
            a.fullscreen = true;
            a.vsync = false;
            a.fpsLimit = 120;
            a.aspectMode = 2;
            a.scaler = 2;
            a.sharpness = 0.55f;
            a.padLayout = 1;
            a.padDeadzone = 22;
            a.padSensitivity = 135;
            a.padInvertY = true;
            a.cheatInfiniteHealth = true;
            a.cheatUnlockComics = true;
            a.modsEnabled = "mymod,other";
            const bool saved = saveSettings(settingsPath, a);
            Settings b;
            const bool loaded = loadSettings(settingsPath, b);
            check(saved && loaded, "settings save and load");
            check(b.width == 3840 && b.height == 2160 && b.fullscreen && !b.vsync && b.fpsLimit == 120,
                  "settings video values round trip");
            check(b.aspectMode == 2 && b.scaler == 2 && std::fabs(b.sharpness - 0.55f) < 0.001f,
                  "settings aspect, scaler and sharpness round trip");
            check(b.padLayout == 1 && b.padDeadzone == 22 && b.padSensitivity == 135 && b.padInvertY,
                  "settings controller values round trip");
            check(b.cheatInfiniteHealth && b.cheatUnlockComics && !b.cheatInfiniteSpirit &&
                      g_cheatInfiniteHealth.load() && g_cheatUnlockComics.load(),
                  "settings cheat values apply to runtime flags");
            check(b.modsEnabled == "mymod,other", "settings mods list round trip");
            resetCheatFlags();
        }

        // 2. Cheat memory patches and observation hooks.
        {
            resetCheatFlags();
            std::vector<uint8_t> ram(32u * 1024u * 1024u, 0u);
            g_cheatUnlockAllCheats.store(true);
            g_cheatUnlockComics.store(true);
            const bool any = cheatsTick(ram.data());
            check(any && g_anyCheatEnabled.load(), "cheatsTick reports active cheat");
            check(readU32(ram, 0x6BD890u) == 1u, "Unlock All Cheats writes 0x6BD890");
            check(readU32(ram, 0x6BDD68u) == 4u && readU32(ram, 0x6BDF48u) == 3u && readU32(ram, 0x6BE288u) == 1u,
                  "Unlock All Comics writes all comic flags");
            resetCheatFlags();
            const bool anyAfter = cheatsTick(ram.data());
            check(!anyAfter && !g_anyCheatEnabled.load(), "cheatsTick reports no cheat after reset");

            const uint32_t player = 0x00100000u;
            writeF32(ram, player + 0xB1Cu, 100.0f);
            writeF32(ram, player + 0xB20u, 50.0f);
            g_achFirstRide.store(false);
            g_achHellsEdge.store(false);
            observeHealth(ram.data(), player);
            check(g_achFirstRide.load() && !g_achHellsEdge.load(), "observeHealth sets First Ride only at safe health");
            writeF32(ram, player + 0xB20u, 10.0f);
            observeHealth(ram.data(), player);
            check(g_achHellsEdge.load(), "observeHealth sets Hell's Edge at 10 percent health");

            writeF32(ram, player + 0xEA8u, 100.0f);
            writeF32(ram, player + 0xEA0u, 100.0f);
            g_achSpiritFull.store(false);
            observeSpirit(ram.data(), player);
            check(g_achSpiritFull.load(), "observeSpirit sets Spirit Full at full gauge");

            writeU32(ram, player + 0xB10u, 5u);
            writeU32(ram, player + 0xB14u, 5u);
            g_achLinkFull.store(false);
            observeLink(ram.data(), player);
            check(g_achLinkFull.load(), "observeLink sets Full Link at full gauge");
            g_achFirstRide.store(false);
            g_achHellsEdge.store(false);
            g_achSpiritFull.store(false);
            g_achLinkFull.store(false);
        }

        // 3. Mod scanner and toggle helpers.
        {
            const std::filesystem::path modsDir = tempRoot / "mods";
            const std::filesystem::path modDir = modsDir / "hd_textures";
            std::filesystem::create_directories(modDir, ec);
            {
                std::ofstream meta(modDir / "mod.json");
                meta << "{\n  \"name\": \"HD Textures\",\n  \"version\": \"1.2\",\n  \"author\": \"Tester\",\n  \"description\": \"High resolution textures\"\n}\n";
            }
            {
                std::ofstream data(modDir / "GR.ARC", std::ios::binary);
                data << "modded";
            }
            auto mods = scanMods(modsDir, "hd_textures");
            check(mods.size() == 1, "mods scan finds one mod folder");
            if (!mods.empty())
            {
                check(mods[0].id == "hd_textures" && mods[0].name == "HD Textures" && mods[0].version == "1.2" &&
                          mods[0].author == "Tester" && mods[0].enabled,
                      "mod.json metadata and enabled state load");
                check(toggleModInCsv("hd_textures", "hd_textures", false).empty(), "mod toggle off");
                check(toggleModInCsv("", "hd_textures", true) == "hd_textures", "mod toggle on");
                check(isModEnabled("a,hd_textures,b", "hd_textures") && !isModEnabled("a,b", "hd_textures"), "mod csv lookup");
            }
            auto disabled = scanMods(modsDir, "");
            check(disabled.size() == 1 && !disabled[0].enabled, "mods scan respects empty enabled list");
        }

        // 4. ISO9660 extractor with a synthetic disc image.
        {
            const std::vector<uint8_t> iso = buildTestIso(true);
            const std::filesystem::path isoPath = tempRoot / "test.iso";
            {
                std::ofstream out(isoPath, std::ios::binary | std::ios::trunc);
                out.write(reinterpret_cast<const char *>(iso.data()), static_cast<std::streamsize>(iso.size()));
            }
            const std::filesystem::path outDir = tempRoot / "extract";
            std::vector<float> progressValues;
            IsoExtractResult r = extractGhostRiderIso(isoPath, outDir, [&](float p, const std::string &) { progressValues.push_back(p); });
            check(r.ok, "ISO9660 extraction succeeds on test image");
            check(r.files == 4, "ISO9660 extraction finds all files");
            check(readAll(outDir / "SLUS_213.06") == "ELF_PAYLOAD_1", "extracted ELF content matches");
            check(readAll(outDir / "SYSTEM.CNF") == "BOOT2=cdrom0:SLUS_2", "extracted SYSTEM.CNF content matches");
            check(readAll(outDir / "DATA" / "HELLO.TXT") == "HELLO", "extracted nested file content matches");
            check(!progressValues.empty() && progressValues.back() >= 0.99f, "ISO9660 extraction reports progress to 1.0");

            // Wrong disc: no GR.ARC in root.
            const std::filesystem::path wrongIsoPath = tempRoot / "wrong.iso";
            {
                const std::vector<uint8_t> wrongIso = buildTestIso(false);
                std::ofstream out(wrongIsoPath, std::ios::binary | std::ios::trunc);
                out.write(reinterpret_cast<const char *>(wrongIso.data()), static_cast<std::streamsize>(wrongIso.size()));
            }
            IsoExtractResult wrong = extractGhostRiderIso(wrongIsoPath, tempRoot / "wrong_out", nullptr);
            check(!wrong.ok && wrong.wrongInput, "ISO9660 extractor rejects a non Ghost Rider image");

            const std::filesystem::path garbagePath = tempRoot / "garbage.iso";
            {
                std::ofstream out(garbagePath, std::ios::binary | std::ios::trunc);
                std::vector<char> zeros(40 * 2048, 0);
                out.write(zeros.data(), static_cast<std::streamsize>(zeros.size()));
            }
            IsoExtractResult garbage = extractGhostRiderIso(garbagePath, tempRoot / "garbage_out", nullptr);
            check(!garbage.ok && garbage.wrongInput, "ISO9660 extractor rejects an image without a volume descriptor");
        }

        // 5. Upscaler detection smoke test.
        {
            const UpscalerInfo info = detectUpscalers();
            check(!info.gpuName.empty() && !info.fsr4Status.empty() && !info.dlss5Status.empty() && !info.spatialStatus.empty(),
                  "upscaler status detection returns complete, honest status text");
        }

        std::filesystem::remove_all(tempRoot, ec);
        std::printf("[selftest] %s (%d failure%s)\n", g_failures == 0 ? "ALL PASS" : "FAILED", g_failures, g_failures == 1 ? "" : "s");
        return g_failures == 0;
    }
}
