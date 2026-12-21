// Ghost Rider Recomp - runtime cheat switches used by patched recompiled code.
// This file is part of the clean-room project runtime. No game code lives here.
#pragma once

#include <atomic>
#include <cstdint>

namespace ghostrider
{
    // Toggled by the in-game launcher (Cheats tab) and by RecompLauncher settings.
    inline std::atomic<bool> g_cheatInfiniteHealth{false};
    inline std::atomic<bool> g_cheatInfiniteSpirit{false};
    inline std::atomic<bool> g_cheatMaxLinkCharge{false};
    inline std::atomic<bool> g_cheatInfiniteSouls{false};
    inline std::atomic<bool> g_cheatExtraSouls{false};
    inline std::atomic<bool> g_cheatQuickMaxSouls{false};
    inline std::atomic<bool> g_cheatUnlockAllCheats{false};
    inline std::atomic<bool> g_cheatUnlockComics{false};
    inline std::atomic<bool> g_cheatUnlockMovies{false};
    inline std::atomic<bool> g_cheatUnlockGallery{false};
    inline std::atomic<bool> g_cheatMaxSpecials{false};
    inline std::atomic<bool> g_cheatMaxMoves{false};
    inline std::atomic<bool> g_anyCheatEnabled{false};

    // Called from the cheat-hook sites in the locally generated C++.
    void observeHealth(const uint8_t *rdram, uint32_t playerAddr);
    void observeSpirit(const uint8_t *rdram, uint32_t playerAddr);
    void observeLink(const uint8_t *rdram, uint32_t playerAddr);

    // Applies memory-patch cheats for this frame. Returns true if any cheat is active.
    bool cheatsTick(uint8_t *rdram);
}
