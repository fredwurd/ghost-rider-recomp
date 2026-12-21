#pragma once
#include <cstdint>
#include <filesystem>

namespace ghostrider
{
    void achievementsInit(const uint8_t *rdram, const std::filesystem::path &dataDir);
    void achievementsTick(const uint8_t *rdram);
    void achievementsShutdown();
    void achievementsNotifyCasual(const char *reason);
    void achievementsSetPresence(const char *text);
    bool achievementsConnected();

    // Bitmask of achievements unlocked during this session, in the order of the
    // achievement table in the launcher UI and achievements/ghost-rider.json.
    uint32_t achievementsSessionUnlockedMask();
}
