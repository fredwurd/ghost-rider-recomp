#include "ghostrider_cheats.h"
#include "ghostrider_achievements.h"

#include <cstring>

namespace ghostrider
{
    extern std::atomic<bool> g_achFirstRide;
    extern std::atomic<bool> g_achHellsEdge;
    extern std::atomic<bool> g_achSpiritFull;
    extern std::atomic<bool> g_achLinkFull;

    namespace
    {
        constexpr uint32_t kRdramSize = 32u * 1024u * 1024u;

        bool safeRead(const uint8_t *rdram, uint32_t guestAddr, void *out, size_t size)
        {
            if (!rdram || !out)
            {
                return false;
            }
            const uint32_t phys = guestAddr & 0x01FFFFFFu;
            if (phys >= kRdramSize || size > kRdramSize - phys)
            {
                return false;
            }
            std::memcpy(out, rdram + phys, size);
            return true;
        }

        void safeWriteU32(uint8_t *rdram, uint32_t guestAddr, uint32_t value)
        {
            if (!rdram)
            {
                return;
            }
            const uint32_t phys = guestAddr & 0x01FFFFFFu;
            if (phys + 4u > kRdramSize)
            {
                return;
            }
            std::memcpy(rdram + phys, &value, sizeof(value));
        }

        float readFloatField(const uint8_t *rdram, uint32_t playerAddr, uint32_t offset, bool &ok)
        {
            uint32_t bits = 0u;
            ok = safeRead(rdram, playerAddr + offset, &bits, sizeof(bits));
            float value = 0.0f;
            if (ok)
            {
                std::memcpy(&value, &bits, sizeof(value));
            }
            return value;
        }

        struct PatchEntry
        {
            uint32_t address;
            uint32_t value;
        };

        constexpr PatchEntry kUnlockAllCheats[] = {
            {0x006BD890u, 1u},
        };

        constexpr PatchEntry kUnlockComics[] = {
            {0x006BDD68u, 4u}, {0x006BDDA8u, 1u}, {0x006BDDE8u, 1u},
            {0x006BDEC8u, 6u}, {0x006BDF48u, 3u}, {0x006BDF88u, 1u},
            {0x006BDFC8u, 1u}, {0x006BE248u, 3u}, {0x006BE288u, 1u},
        };

        constexpr PatchEntry kUnlockMovies[] = {
            {0x006BE628u, 1u}, {0x006BE668u, 1u}, {0x006BE6C8u, 1u}, {0x006BE728u, 1u},
        };

        constexpr PatchEntry kUnlockGallery[] = {
            {0x006BEB08u, 1u}, {0x006BEB68u, 1u}, {0x006BEBC8u, 1u},
            {0x006BEE28u, 1u}, {0x006BEE88u, 1u},
        };

        constexpr PatchEntry kMaxSpecials[] = {
            {0x006BEF48u, 3u}, {0x006BEFE8u, 2u}, {0x006BF088u, 2u},
            {0x006BF168u, 4u}, {0x006BF248u, 4u},
        };

        constexpr PatchEntry kMaxMoves[] = {
            {0x006BF368u, 6u}, {0x006BF688u, 6u}, {0x006BF7A8u, 6u},
        };

        template <size_t N>
        void applyPatchList(uint8_t *rdram, const PatchEntry (&entries)[N])
        {
            for (const auto &entry : entries)
            {
                safeWriteU32(rdram, entry.address, entry.value);
            }
        }
    }

    void observeHealth(const uint8_t *rdram, uint32_t playerAddr)
    {
        if (!rdram || playerAddr == 0u)
        {
            return;
        }
        bool okCur = false, okMax = false;
        const float current = readFloatField(rdram, playerAddr, 0xB20u, okCur);
        const float maximum = readFloatField(rdram, playerAddr, 0xB1Cu, okMax);
        if (!okCur || !okMax || !(maximum > 0.0f))
        {
            return;
        }
        if (current > 0.0f)
        {
            g_achFirstRide.store(true, std::memory_order_release);
            if (current / maximum <= 0.15f)
            {
                g_achHellsEdge.store(true, std::memory_order_release);
            }
        }
    }

    void observeSpirit(const uint8_t *rdram, uint32_t playerAddr)
    {
        if (!rdram || playerAddr == 0u)
        {
            return;
        }
        bool okCur = false, okMax = false;
        const float current = readFloatField(rdram, playerAddr, 0xEA0u, okCur);
        const float maximum = readFloatField(rdram, playerAddr, 0xEA8u, okMax);
        if (okCur && okMax && maximum > 0.0f && current >= maximum * 0.999f)
        {
            g_achSpiritFull.store(true, std::memory_order_release);
        }
    }

    void observeLink(const uint8_t *rdram, uint32_t playerAddr)
    {
        if (!rdram || playerAddr == 0u)
        {
            return;
        }
        uint32_t current = 0u, maximum = 0u;
        if (safeRead(rdram, playerAddr + 0xB14u, &current, sizeof(current)) &&
            safeRead(rdram, playerAddr + 0xB10u, &maximum, sizeof(maximum)) &&
            maximum > 0u && current >= maximum)
        {
            g_achLinkFull.store(true, std::memory_order_release);
        }
    }

    // Applies the memory-patch cheats for this frame and returns true if any cheat
    // (instruction hook or data patch) is active.
    bool cheatsTick(uint8_t *rdram)
    {
        const bool any =
            g_cheatInfiniteHealth.load(std::memory_order_relaxed) ||
            g_cheatInfiniteSpirit.load(std::memory_order_relaxed) ||
            g_cheatMaxLinkCharge.load(std::memory_order_relaxed) ||
            g_cheatInfiniteSouls.load(std::memory_order_relaxed) ||
            g_cheatExtraSouls.load(std::memory_order_relaxed) ||
            g_cheatQuickMaxSouls.load(std::memory_order_relaxed) ||
            g_cheatUnlockAllCheats.load(std::memory_order_relaxed) ||
            g_cheatUnlockComics.load(std::memory_order_relaxed) ||
            g_cheatUnlockMovies.load(std::memory_order_relaxed) ||
            g_cheatUnlockGallery.load(std::memory_order_relaxed) ||
            g_cheatMaxSpecials.load(std::memory_order_relaxed) ||
            g_cheatMaxMoves.load(std::memory_order_relaxed);
        g_anyCheatEnabled.store(any, std::memory_order_relaxed);

        if (!rdram)
        {
            return any;
        }
        if (g_cheatUnlockAllCheats.load(std::memory_order_relaxed))
            applyPatchList(rdram, kUnlockAllCheats);
        if (g_cheatUnlockComics.load(std::memory_order_relaxed))
            applyPatchList(rdram, kUnlockComics);
        if (g_cheatUnlockMovies.load(std::memory_order_relaxed))
            applyPatchList(rdram, kUnlockMovies);
        if (g_cheatUnlockGallery.load(std::memory_order_relaxed))
            applyPatchList(rdram, kUnlockGallery);
        if (g_cheatMaxSpecials.load(std::memory_order_relaxed))
            applyPatchList(rdram, kMaxSpecials);
        if (g_cheatMaxMoves.load(std::memory_order_relaxed))
            applyPatchList(rdram, kMaxMoves);
        return any;
    }
}
