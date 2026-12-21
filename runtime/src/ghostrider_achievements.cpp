#include "ghostrider_achievements.h"

#include "rl_achievements.h"

#include <atomic>
#include <cstring>
#include <string>

namespace
{
    constexpr uint32_t kRdramSize = 32u * 1024u * 1024u;
    const uint8_t *g_rdram = nullptr;
    std::atomic<bool> g_initialized{false};
    std::atomic<uint32_t> g_sessionUnlockedMask{0u};

    constexpr uint32_t kBitFirstRide = 1u << 0;
    constexpr uint32_t kBitHellsEdge = 1u << 1;
    constexpr uint32_t kBitSpiritFull = 1u << 2;
    constexpr uint32_t kBitLinkFull = 1u << 3;
    constexpr uint32_t kBitCheatMaster = 1u << 4;
    constexpr uint32_t kBitComics = 1u << 5;
    constexpr uint32_t kBitMovies = 1u << 6;
    constexpr uint32_t kBitGallery = 1u << 7;
    constexpr uint32_t kBitSpecials = 1u << 8;
    constexpr uint32_t kBitMoves = 1u << 9;

    void markSession(uint32_t bit)
    {
        g_sessionUnlockedMask.fetch_or(bit, std::memory_order_relaxed);
    }

    uint32_t readPs2Ram(uint32_t address, uint8_t *buffer, uint32_t numBytes, void *)
    {
        const uint8_t *rdram = g_rdram;
        if (!rdram || !buffer || numBytes == 0u)
        {
            return 0u;
        }
        address &= 0x01FFFFFFu; // EE physical window (0x20xxxxxx -> 0x00xxxxxx)
        if (address >= kRdramSize || numBytes > kRdramSize - address)
        {
            return 0u;
        }
        std::memcpy(buffer, rdram + address, numBytes);
        return numBytes;
    }

    void fireOnce(std::atomic<bool> &flag, const char *event, uint32_t bit)
    {
        if (flag.exchange(false, std::memory_order_acq_rel))
        {
            markSession(bit);
            rl_ach_event(event);
        }
    }

    void fireOnceSession(std::atomic<bool> &sent, const char *event, uint32_t bit)
    {
        if (!sent.exchange(true, std::memory_order_acq_rel))
        {
            markSession(bit);
            rl_ach_event(event);
        }
    }
}

namespace ghostrider
{
    // Latches set from the generated-code observe hooks (game thread) and consumed
    // by achievementsTick (render thread).
    std::atomic<bool> g_achFirstRide{false};
    std::atomic<bool> g_achHellsEdge{false};
    std::atomic<bool> g_achSpiritFull{false};
    std::atomic<bool> g_achLinkFull{false};

    void achievementsInit(const uint8_t *rdram, const std::filesystem::path &dataDir)
    {
        g_rdram = rdram;
        (void)dataDir;
        g_sessionUnlockedMask.store(0u, std::memory_order_relaxed);
        rl_ach_set_info("ghostriderrecomp", "0.1.0");
        rl_ach_init("ps2", readPs2Ram, nullptr);
        g_initialized.store(true, std::memory_order_release);
    }

    void achievementsTick(const uint8_t *rdram)
    {
        if (!g_initialized.load(std::memory_order_acquire))
        {
            return;
        }
        if (rdram)
        {
            g_rdram = rdram;
        }
        rl_ach_frame();

        fireOnce(g_achFirstRide, "first_ride", kBitFirstRide);
        fireOnce(g_achHellsEdge, "hells_edge", kBitHellsEdge);
        fireOnce(g_achSpiritFull, "spirit_full", kBitSpiritFull);
        fireOnce(g_achLinkFull, "link_full", kBitLinkFull);

        const uint8_t *ram = g_rdram;
        if (!ram)
        {
            return;
        }
        auto readU32 = [ram](uint32_t address) -> uint32_t
        {
            address &= 0x01FFFFFFu;
            if (address + 4u > kRdramSize)
            {
                return 0u;
            }
            uint32_t value = 0u;
            std::memcpy(&value, ram + address, sizeof(value));
            return value;
        };

        // Fixed game data unlocked through play or via the cheat layer.
        if (readU32(0x006BD890u) >= 1u)
        {
            static std::atomic<bool> s_sent{false};
            fireOnceSession(s_sent, "cheat_master", kBitCheatMaster);
        }

        const bool comics =
            readU32(0x006BDD68u) >= 4u && readU32(0x006BDDA8u) >= 1u && readU32(0x006BDDE8u) >= 1u &&
            readU32(0x006BDEC8u) >= 6u && readU32(0x006BDF48u) >= 3u && readU32(0x006BDF88u) >= 1u &&
            readU32(0x006BDFC8u) >= 1u && readU32(0x006BE248u) >= 3u && readU32(0x006BE288u) >= 1u;
        if (comics)
        {
            static std::atomic<bool> s_sent{false};
            fireOnceSession(s_sent, "comics_complete", kBitComics);
        }

        const bool movies =
            readU32(0x006BE628u) >= 1u && readU32(0x006BE668u) >= 1u &&
            readU32(0x006BE6C8u) >= 1u && readU32(0x006BE728u) >= 1u;
        if (movies)
        {
            static std::atomic<bool> s_sent{false};
            fireOnceSession(s_sent, "movies_complete", kBitMovies);
        }

        const bool gallery =
            readU32(0x006BEB08u) >= 1u && readU32(0x006BEB68u) >= 1u && readU32(0x006BEBC8u) >= 1u &&
            readU32(0x006BEE28u) >= 1u && readU32(0x006BEE88u) >= 1u;
        if (gallery)
        {
            static std::atomic<bool> s_sent{false};
            fireOnceSession(s_sent, "gallery_complete", kBitGallery);
        }

        const bool specials =
            readU32(0x006BEF48u) >= 3u && readU32(0x006BEFE8u) >= 2u && readU32(0x006BF088u) >= 2u &&
            readU32(0x006BF168u) >= 4u && readU32(0x006BF248u) >= 4u;
        if (specials)
        {
            static std::atomic<bool> s_sent{false};
            fireOnceSession(s_sent, "specials_max", kBitSpecials);
        }

        const bool moves =
            readU32(0x006BF368u) >= 6u && readU32(0x006BF688u) >= 6u && readU32(0x006BF7A8u) >= 6u;
        if (moves)
        {
            static std::atomic<bool> s_sent{false};
            fireOnceSession(s_sent, "moves_max", kBitMoves);
        }
    }

    void achievementsShutdown()
    {
        if (g_initialized.exchange(false, std::memory_order_acq_rel))
        {
            rl_ach_shutdown();
        }
    }

    void achievementsNotifyCasual(const char *reason)
    {
        if (g_initialized.load(std::memory_order_acquire))
        {
            rl_ach_casual(reason);
        }
    }

    void achievementsSetPresence(const char *text)
    {
        if (g_initialized.load(std::memory_order_acquire))
        {
            rl_ach_presence(text);
        }
    }

    bool achievementsConnected()
    {
        return g_initialized.load(std::memory_order_acquire) && rl_ach_connected();
    }

    uint32_t achievementsSessionUnlockedMask()
    {
        return g_sessionUnlockedMask.load(std::memory_order_relaxed);
    }
}
