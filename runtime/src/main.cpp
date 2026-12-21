#include "ps2_runtime.h"

#include "ghostrider_achievements.h"
#include "ghostrider_cheats.h"
#include "ghostrider_config.h"
#include "ghostrider_iso.h"
#include "ghostrider_launcher_ui.h"
#include "ghostrider_mods.h"
#include "ghostrider_selftest.h"
#include "ghostrider_upscalers.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{
    constexpr const char *kVersion = "0.1.0";

    struct CliOptions
    {
        bool prepare = false;
        bool selfTest = false;
        bool showHelp = false;
        bool showVersion = false;
        std::filesystem::path gameArg;
        std::filesystem::path dataArg;
    };

    void printUsage()
    {
        std::cout
            << "Ghost Rider Recomp " << kVersion << " (PS2, USA, SLUS-21306)\n"
            << "Usage:\n"
            << "  GhostRiderRecomp.exe [--game <SLUS_213.06>] [--data <folder>]\n"
            << "  GhostRiderRecomp.exe --prepare --game <disc.iso> [--data <folder>]\n"
            << "  GhostRiderRecomp.exe --self-test\n"
            << "Keys:\n"
            << "  F1 / Esc / gamepad Select : open and close the launcher\n"
            << "  F11 : toggle fullscreen      F12 : save a screenshot\n";
    }

    CliOptions parseArgs(int argc, char *argv[])
    {
        CliOptions opts;
        for (int i = 1; i < argc; ++i)
        {
            const std::string arg = argv[i] ? argv[i] : "";
            if (arg == "--prepare")
                opts.prepare = true;
            else if (arg == "--self-test")
                opts.selfTest = true;
            else if (arg == "--help" || arg == "-h" || arg == "/?")
                opts.showHelp = true;
            else if (arg == "--version")
                opts.showVersion = true;
            else if (arg.rfind("--game=", 0) == 0)
                opts.gameArg = arg.substr(7);
            else if (arg == "--game" && i + 1 < argc)
                opts.gameArg = argv[++i];
            else if (arg.rfind("--data=", 0) == 0)
                opts.dataArg = arg.substr(7);
            else if (arg == "--data" && i + 1 < argc)
                opts.dataArg = argv[++i];
            else if (!arg.empty() && arg[0] != '-' && opts.gameArg.empty())
                opts.gameArg = arg;
        }
        return opts;
    }

    std::filesystem::path executableDir()
    {
#if defined(_WIN32)
        wchar_t buffer[MAX_PATH]{};
        const DWORD len = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
        if (len > 0 && len < MAX_PATH)
        {
            std::error_code ec;
            const std::filesystem::path p = std::filesystem::path(buffer).parent_path();
            const std::filesystem::path abs = std::filesystem::absolute(p, ec);
            return (ec ? p : abs).lexically_normal();
        }
#endif
        std::error_code ec;
        return std::filesystem::current_path(ec).lexically_normal();
    }

    std::filesystem::path absoluteNormal(const std::filesystem::path &p)
    {
        std::error_code ec;
        const std::filesystem::path abs = std::filesystem::absolute(p, ec);
        return (ec ? p : abs).lexically_normal();
    }

    std::filesystem::path resolveDataDir(const CliOptions &opts)
    {
        if (!opts.dataArg.empty())
            return absoluteNormal(opts.dataArg);
        std::error_code ec;
        const std::filesystem::path exeDir = executableDir();
        const std::filesystem::path cwd = std::filesystem::current_path(ec);
        if (std::filesystem::is_directory(exeDir / "game", ec))
            return exeDir;
        if (!ec && std::filesystem::is_directory(cwd / "game", ec))
            return cwd;
        return exeDir;
    }

    void setupTerminateLogger()
    {
        std::set_terminate([]()
                           {
                               std::cerr << "[GhostRiderRecomp][terminate] unhandled exception" << std::endl;
                               const std::exception_ptr ep = std::current_exception();
                               if (ep)
                               {
                                   try
                                   {
                                       std::rethrow_exception(ep);
                                   }
                                   catch (const std::exception &e)
                                   {
                                       std::cerr << "[GhostRiderRecomp][terminate] " << e.what() << std::endl;
                                   }
                                   catch (...)
                                   {
                                       std::cerr << "[GhostRiderRecomp][terminate] non-std exception" << std::endl;
                                   }
                               }
                               std::abort();
                           });
    }

    int runPrepare(const CliOptions &opts, const std::filesystem::path &dataDir)
    {
        if (opts.gameArg.empty())
        {
            std::printf("error: --prepare needs --game <disc.iso>\n");
            return 1;
        }
        std::filesystem::path isoPath = opts.gameArg;
        std::error_code ec;
        if (!std::filesystem::is_regular_file(isoPath, ec))
        {
            std::printf("wrong-input game Disc image not found: %s\n", isoPath.generic_string().c_str());
            return 2;
        }
        const std::filesystem::path outDir = dataDir / "game";
        std::printf("progress 0.00 Checking Ghost Rider (USA) disc image\n");
        std::fflush(stdout);

        auto progress = [](float value, const std::string &message)
        {
            value = std::clamp(value, 0.0f, 1.0f);
            std::printf("progress %.2f %s\n", value, message.c_str());
            std::fflush(stdout);
        };
        const ghostrider::IsoExtractResult result = ghostrider::extractGhostRiderIso(isoPath, outDir, progress);
        if (!result.ok)
        {
            if (result.wrongInput)
            {
                std::printf("wrong-input game %s\n", result.error.c_str());
                std::fflush(stdout);
                return 2;
            }
            std::printf("error: %s\n", result.error.c_str());
            std::fflush(stdout);
            return 1;
        }

        // Marker file is written last so RecompLauncher's done files only exist after a complete copy.
        const std::filesystem::path marker = outDir / ".ghostrider-prepared";
        {
            std::ofstream out(marker, std::ios::binary | std::ios::trunc);
            out << "ghostriderrecomp " << kVersion << "\n";
        }
        if (!std::filesystem::is_regular_file(marker, ec))
        {
            std::printf("error: could not write setup marker %s\n", marker.generic_string().c_str());
            return 1;
        }
        const double mb = static_cast<double>(result.bytes) / (1024.0 * 1024.0);
        std::printf("progress 1.00 Ghost Rider disc files ready\n");
        std::printf("[GhostRiderRecomp] Extracted %llu files (%.1f MB) to %s\n",
                    static_cast<unsigned long long>(result.files), mb, outDir.generic_string().c_str());
        std::fflush(stdout);
        return 0;
    }
}

int main(int argc, char *argv[])
{
    setupTerminateLogger();
    try
    {
        const CliOptions opts = parseArgs(argc, argv);
        if (opts.showHelp)
        {
            printUsage();
            return 0;
        }
        if (opts.showVersion)
        {
            std::cout << "Ghost Rider Recomp " << kVersion << std::endl;
            return 0;
        }

        const std::filesystem::path dataDir = resolveDataDir(opts);
        if (opts.selfTest)
        {
            std::cout << "[GhostRiderRecomp] Running self-test (no window)" << std::endl;
            return ghostrider::runSelfTests(dataDir) ? 0 : 1;
        }
        if (opts.prepare)
            return runPrepare(opts, dataDir);

        const std::filesystem::path gameDir = dataDir / "game";
        const std::filesystem::path settingsPath = dataDir / "settings.ini";
        const std::filesystem::path modsDir = dataDir / "mods";

        std::filesystem::path elfPath;
        if (!opts.gameArg.empty())
        {
            elfPath = opts.gameArg;
            std::error_code ec;
            if (!std::filesystem::exists(elfPath, ec) && std::filesystem::exists(gameDir / opts.gameArg, ec))
                elfPath = gameDir / opts.gameArg;
        }
        else
        {
            std::error_code ec;
            elfPath = gameDir / "SLUS_213.06";
            if (!std::filesystem::exists(elfPath, ec))
            {
#if defined(GHOSTCOMP_DEFAULT_ELF)
                const std::filesystem::path devPath(GHOSTCOMP_DEFAULT_ELF);
                if (std::filesystem::exists(devPath, ec))
                    elfPath = devPath;
#endif
            }
        }
        elfPath = absoluteNormal(elfPath);
        const std::string elfPathStr = elfPath.string();
        if (!std::filesystem::exists(elfPath))
        {
            std::cerr << "[GhostRiderRecomp] Error: game ELF not found at '" << elfPathStr << "'." << std::endl;
            std::cerr << "[GhostRiderRecomp] Supply your own Ghost Rider (USA) disc dump and run:" << std::endl;
            std::cerr << "  GhostRiderRecomp.exe --prepare --game <your Ghost Rider USA.iso> --data <data folder>" << std::endl;
            return 1;
        }

        ghostrider::Settings settings;
        const bool hadSettings = ghostrider::loadSettings(settingsPath, settings);
        ghostrider::UpscalerInfo upscalers = ghostrider::detectUpscalers();
        std::vector<ghostrider::ModInfo> mods = ghostrider::scanMods(modsDir, settings.modsEnabled);

        std::cout << "[GhostRiderRecomp] Ghost Rider Recomp " << kVersion << std::endl;
        std::cout << "[GhostRiderRecomp] Data: " << dataDir.generic_string() << std::endl;
        std::cout << "[GhostRiderRecomp] ELF:  " << elfPathStr << std::endl;
        std::cout << "[GhostRiderRecomp] Settings: " << (hadSettings ? "loaded " : "defaults ") << settingsPath.generic_string() << std::endl;
        std::cout << "[GhostRiderRecomp] GPU: " << upscalers.gpuName << " (" << upscalers.gpuVendor << ")" << std::endl;
        std::cout << "[GhostRiderRecomp] FSR 4: " << upscalers.fsr4Status << std::endl;
        std::cout << "[GhostRiderRecomp] DLSS 5: " << upscalers.dlss5Status << std::endl;
        std::cout << "[GhostRiderRecomp] Mods enabled: " << ghostrider::enabledModsCsv(mods) << std::endl;

        PS2Runtime runtime;
        PS2Runtime::VideoOptions video;
        video.width = settings.width;
        video.height = settings.height;
        video.fullscreen = settings.fullscreen;
        video.vsync = settings.vsync;
        video.fpsLimit = settings.fpsLimit;
        video.aspectMode = settings.aspectMode;
        video.scaler = settings.scaler;
        video.sharpness = settings.sharpness;
        runtime.setVideoOptions(video);

        PSPadConfig pad;
        pad.layout = settings.padLayout;
        pad.deadzonePercent = settings.padDeadzone;
        pad.sensitivityPercent = settings.padSensitivity;
        pad.invertY = settings.padInvertY;
        runtime.padBackend().configure(pad);

        ghostrider::LauncherUiState uiState;
        uiState.runtime = &runtime;
        uiState.dataDir = dataDir;
        uiState.gameDir = gameDir;
        uiState.settingsPath = settingsPath;
        uiState.settings = &settings;
        uiState.mods = &mods;
        uiState.upscalers = upscalers;
        uiState.saveNow = [&]()
        { ghostrider::saveSettings(settingsPath, settings); };
        uiState.rescanMods = [&]()
        {
            mods = ghostrider::scanMods(modsDir, settings.modsEnabled);
            ghostrider::applyModOverlays(runtime, modsDir, mods);
        };

        runtime.setDebugUiCallbacks(ghostrider::launcherUiInit, ghostrider::launcherUiDraw, ghostrider::launcherUiShutdown, &uiState);

        const std::string windowTitle = "Ghost Rider Recomp | Ghost Rider (PS2, USA) | " + elfPath.filename().string();
        if (!runtime.initialize(windowTitle.c_str()))
        {
            std::cerr << "[GhostRiderRecomp] Failed to initialize PS2Runtime." << std::endl;
            return 1;
        }

        // Mod overlays must be set before the ELF loads and boot files are read.
        ghostrider::applyModOverlays(runtime, modsDir, mods);

        if (!runtime.loadELF(elfPathStr))
        {
            std::cerr << "[GhostRiderRecomp] Failed to load ELF: " << elfPathStr << std::endl;
            std::_Exit(1);
        }

        ghostrider::achievementsInit(runtime.memory().getRDRAM(), dataDir);
        ghostrider::achievementsSetPresence("Playing Ghost Rider");

        std::cout << "[GhostRiderRecomp] ELF loaded. F1 / ESC opens the launcher." << std::endl;
        runtime.run();

        ghostrider::saveSettings(settingsPath, settings);
        ghostrider::achievementsShutdown();
        std::cout.flush();
        std::cerr.flush();
        std::_Exit(0);
    }
    catch (const std::exception &e)
    {
        std::cerr << "[GhostRiderRecomp] Fatal exception: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "[GhostRiderRecomp] Fatal unknown exception." << std::endl;
    }
    std::cout.flush();
    std::cerr.flush();
    std::_Exit(1);
}
