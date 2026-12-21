#include "ghostrider_iso.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <fstream>
#include <system_error>
#include <vector>

namespace ghostrider
{
    namespace
    {
        constexpr uint64_t kSectorSize = 2048;
        constexpr uint32_t kMaxDirectoryBytes = 128u * 1024u * 1024u;
        constexpr int kMaxDepth = 32;

        uint32_t readLe32(const uint8_t *p)
        {
            return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
                   (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
        }

        std::string lowerAscii(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        }

        struct DirEntry
        {
            std::string name;
            uint32_t extent = 0;
            uint32_t size = 0;
            bool isDir = false;
        };

        struct IsoReader
        {
            std::ifstream file;
            uint64_t fileSize = 0;
            std::filesystem::path outDir;
            IsoProgressCallback progress;
            uint64_t bytesCopied = 0;
            uint64_t filesCopied = 0;
            float lastReported = -1.0f;
            std::string error;
            bool wrongInput = false;

            bool fail(const std::string &message, bool wrong = false)
            {
                error = message;
                wrongInput = wrong;
                return false;
            }

            bool readAt(uint64_t offset, void *dst, size_t size)
            {
                if (offset > fileSize || size > fileSize - offset)
                    return false;
                file.clear();
                file.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
                file.read(static_cast<char *>(dst), static_cast<std::streamsize>(size));
                return static_cast<size_t>(file.gcount()) == size;
            }

            void report(float value, const std::string &message, bool force = false)
            {
                value = std::clamp(value, 0.0f, 1.0f);
                if (!force && value - lastReported < 0.01f)
                    return;
                lastReported = value;
                if (progress)
                    progress(value, message);
            }

            bool parseDirectory(uint32_t extent, uint32_t size, std::vector<DirEntry> &entries)
            {
                if (size == 0u || size > kMaxDirectoryBytes)
                    return fail("Invalid directory size in ISO image.");
                std::vector<uint8_t> data(size, 0u);
                if (!readAt(static_cast<uint64_t>(extent) * kSectorSize, data.data(), data.size()))
                    return fail("ISO image is truncated or has a bad directory extent.");
                size_t pos = 0;
                while (pos < data.size())
                {
                    const uint8_t len = data[pos];
                    if (len == 0u)
                    {
                        const size_t nextSector = (pos / kSectorSize + 1u) * kSectorSize;
                        if (nextSector <= pos || nextSector >= data.size())
                            break;
                        pos = nextSector;
                        continue;
                    }
                    if (len < 34u || pos + len > data.size())
                        break;
                    const uint8_t *rec = data.data() + pos;
                    const uint32_t recExtent = readLe32(rec + 2u);
                    const uint32_t recSize = readLe32(rec + 10u);
                    const uint8_t flags = rec[25];
                    const uint8_t nameLen = rec[32];
                    if (33u + nameLen > len)
                    {
                        pos += len;
                        continue;
                    }
                    std::string name(reinterpret_cast<const char *>(rec + 33u), nameLen);
                    pos += len;

                    if (nameLen == 1u && (static_cast<uint8_t>(name[0]) == 0x00u || static_cast<uint8_t>(name[0]) == 0x01u))
                        continue;
                    const size_t semicolon = name.find(';');
                    if (semicolon != std::string::npos)
                        name.resize(semicolon);
                    while (!name.empty() && name.back() == ' ')
                        name.pop_back();
                    if (name.empty() || name == "." || name == "..")
                        continue;
                    if (name.find('/') != std::string::npos || name.find('\\') != std::string::npos ||
                        name.find(':') != std::string::npos || name.find('\0') != std::string::npos)
                        continue;

                    DirEntry entry;
                    entry.name = name;
                    entry.extent = recExtent;
                    entry.size = recSize;
                    entry.isDir = (flags & 0x02u) != 0u;
                    entries.push_back(std::move(entry));
                }
                return true;
            }

            bool extractFile(const DirEntry &entry, const std::filesystem::path &relativePath)
            {
                const uint64_t offset = static_cast<uint64_t>(entry.extent) * kSectorSize;
                if (offset > fileSize || entry.size > fileSize - offset)
                    return fail("ISO image is truncated: file extends past end of image.");
                const std::filesystem::path outPath = outDir / relativePath;
                std::error_code ec;
                if (outPath.has_parent_path())
                    std::filesystem::create_directories(outPath.parent_path(), ec);
                std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
                if (!out)
                    return fail("Cannot write extracted file: " + outPath.generic_string());
                file.clear();
                file.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
                std::vector<char> buffer(1024 * 1024);
                uint64_t remaining = entry.size;
                uint64_t doneInFile = 0;
                while (remaining > 0u)
                {
                    const size_t chunk = static_cast<size_t>(std::min<uint64_t>(remaining, buffer.size()));
                    file.read(buffer.data(), static_cast<std::streamsize>(chunk));
                    const std::streamsize got = file.gcount();
                    if (got <= 0)
                        return fail("Unexpected end of ISO image while reading " + relativePath.generic_string());
                    out.write(buffer.data(), got);
                    if (!out)
                        return fail("Disk write failed while extracting: " + outPath.generic_string());
                    remaining -= static_cast<uint64_t>(got);
                    doneInFile += static_cast<uint64_t>(got);
                    bytesCopied += static_cast<uint64_t>(got);
                    const float pct = fileSize > 0 ? 0.01f + 0.98f * static_cast<float>(static_cast<double>(bytesCopied) / static_cast<double>(fileSize)) : 0.5f;
                    report(pct, "Extracting " + relativePath.generic_string());
                }
                (void)doneInFile;
                ++filesCopied;
                return true;
            }

            bool extractDirectory(uint32_t extent, uint32_t size, const std::filesystem::path &relativePath, int depth)
            {
                if (depth > kMaxDepth)
                    return fail("ISO directory tree is too deep.");
                std::vector<DirEntry> entries;
                if (!parseDirectory(extent, size, entries))
                    return false;
                std::stable_sort(entries.begin(), entries.end(), [](const DirEntry &a, const DirEntry &b)
                                 { return !a.isDir && b.isDir; });
                for (const auto &entry : entries)
                {
                    const std::filesystem::path child = relativePath.empty() ? std::filesystem::path(entry.name) : relativePath / entry.name;
                    if (entry.isDir)
                    {
                        if (entry.name == "SYSTEM.CNF" || entry.name == "SLUS_213.06")
                            continue;
                        std::error_code ec;
                        std::filesystem::create_directories(outDir / child, ec);
                        if (!extractDirectory(entry.extent, entry.size, child, depth + 1))
                            return false;
                    }
                    else
                    {
                        if (!extractFile(entry, child))
                            return false;
                    }
                }
                return true;
            }
        };
    }

    IsoExtractResult extractGhostRiderIso(const std::filesystem::path &isoPath,
                                          const std::filesystem::path &outDir,
                                          const IsoProgressCallback &progress)
    {
        IsoExtractResult result;
        IsoReader reader;
        reader.outDir = outDir;
        reader.progress = progress;
        reader.file.open(isoPath, std::ios::binary);
        if (!reader.file)
        {
            reader.fail("Cannot open disc image: " + isoPath.generic_string(), true);
            result.error = reader.error;
            result.wrongInput = reader.wrongInput;
            return result;
        }
        std::error_code ec;
        reader.fileSize = std::filesystem::file_size(isoPath, ec);
        if (ec || reader.fileSize < 33u * kSectorSize)
        {
            reader.fail("Disc image is too small to be a PS2 DVD ISO.", true);
            result.error = reader.error;
            result.wrongInput = reader.wrongInput;
            return result;
        }
        if (progress)
            progress(0.0f, "Reading ISO9660 volume descriptors");

        std::array<uint8_t, kSectorSize> sector{};
        bool foundPvd = false;
        uint32_t rootExtent = 0;
        uint32_t rootSize = 0;
        for (uint64_t lba = 16; lba < 16 + 32; ++lba)
        {
            if (static_cast<uint64_t>(lba + 1) * kSectorSize > reader.fileSize)
                break;
            if (!reader.readAt(lba * kSectorSize, sector.data(), sector.size()))
                break;
            if (std::memcmp(sector.data() + 1, "CD001", 5) != 0)
            {
                if (lba == 16)
                    break;
                continue;
            }
            const uint8_t type = sector[0];
            if (type == 1u)
            {
                const uint8_t *root = sector.data() + 156;
                const uint8_t recLen = root[0];
                if (recLen < 34u)
                    break;
                rootExtent = readLe32(root + 2u);
                rootSize = readLe32(root + 10u);
                foundPvd = true;
                break;
            }
            if (type == 255u)
                break;
        }
        if (!foundPvd || rootSize == 0u)
        {
            reader.fail("Not a PS2 DVD ISO9660 image (no primary volume descriptor found).", true);
            result.error = reader.error;
            result.wrongInput = reader.wrongInput;
            return result;
        }

        std::vector<DirEntry> rootEntries;
        if (!reader.parseDirectory(rootExtent, rootSize, rootEntries))
        {
            result.error = reader.error;
            result.wrongInput = reader.wrongInput;
            return result;
        }
        bool hasElf = false;
        bool hasSystemCnf = false;
        bool hasGrArc = false;
        for (const auto &entry : rootEntries)
        {
            const std::string lower = lowerAscii(entry.name);
            if (!entry.isDir && lower == "slus_213.06")
                hasElf = true;
            if (!entry.isDir && lower == "system.cnf")
                hasSystemCnf = true;
            if (!entry.isDir && lower == "gr.arc")
                hasGrArc = true;
        }
        if (!hasElf || !hasSystemCnf || !hasGrArc)
        {
            reader.fail("This is not Ghost Rider (USA, SLUS-21306). Expected SLUS_213.06, SYSTEM.CNF and GR.ARC in the disc root.", true);
            result.error = reader.error;
            result.wrongInput = reader.wrongInput;
            return result;
        }

        std::filesystem::create_directories(outDir, ec);
        if (ec)
        {
            reader.fail("Cannot create game data folder: " + outDir.generic_string());
            result.error = reader.error;
            return result;
        }

        if (!reader.extractDirectory(rootExtent, rootSize, {}, 0))
        {
            result.error = reader.error;
            result.wrongInput = reader.wrongInput;
            return result;
        }
        reader.report(1.0f, "Ghost Rider disc files ready", true);
        result.ok = true;
        result.files = reader.filesCopied;
        result.bytes = reader.bytesCopied;
        return result;
    }
}
