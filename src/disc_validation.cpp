// SPDX-License-Identifier: GPL-3.0-only
#include "disc_validation.hpp"
#include <starlet/disc/image.hpp>
#include <starlet/disc/fst.hpp>
#include <starlet/disc/sha1.hpp>
#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <unistd.h>

namespace ww {
namespace {
void field(starlet::disc::Sha1& sha, const std::string& s) {
    sha.update(s.data(), s.size()); const char zero = 0; sha.update(&zero, 1);
}
bool ends(const std::string& s, const std::string& ending) {
    return s.size() >= ending.size() && s.compare(s.size()-ending.size(), ending.size(), ending) == 0;
}
}
DiscInfo inspect_disc(const std::string& path) {
    auto image = starlet::disc::open_disc_image(path);
    starlet::disc::GameVolume volume(*image);
    const auto boot = volume.boot();
    DiscInfo result;
    result.id.assign(reinterpret_cast<const char*>(boot.data()), 6);
    result.revision = boot[7];
    if (volume.wii() || std::memcmp(boot.data(), "GZLE01", 6) || boot[6] != 0 || boot[7] != 0)
        throw std::runtime_error("This port accepts only GameCube USA GZLE01, disc 0, revision 0. Use an unmodified dump of your own disc.");
    const auto dol = volume.main_dol();
    const auto fst_bytes = volume.fst();
    const starlet::disc::FileTable table(fst_bytes, volume.shift());
    result.dol_sha1 = starlet::disc::sha1_hex(dol.data(), dol.size());
    starlet::disc::Sha1 fingerprint;
    field(fingerprint, "ww-disc-fingerprint-r1");
    fingerprint.update(boot.data(), boot.size());
    fingerprint.update(dol.data(), dol.size());
    fingerprint.update(fst_bytes.data(), fst_bytes.size());
    std::array<std::uint8_t, 65536> buffer;
    for (std::uint32_t i = 0; i < table.size(); ++i) {
        const auto& e = table.entry(i);
        if (e.directory) continue;
        std::string name = e.name;
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return std::tolower(c); });
        const bool archive = name == "rels.arc";
        if (!archive && !ends(name, ".rel") && !ends(name, ".rel.lz")) continue;
        const std::uint64_t limit = archive ? (128u << 20) : (32u << 20);
        if (e.length > limit || e.offset > volume.size() || e.length > volume.size() - e.offset)
            throw std::runtime_error("Invalid or oversized module file: " + table.path(i));
        if (++result.module_files > 8192) throw std::runtime_error("Too many module files");
        result.rels_archive |= archive;
        field(fingerprint, table.path(i));
        for (std::uint64_t n = 0; n < e.length;) {
            const auto count = static_cast<std::size_t>(std::min<std::uint64_t>(buffer.size(), e.length - n));
            volume.read(e.offset + n, buffer.data(), count);
            fingerprint.update(buffer.data(), count); n += count;
        }
    }
    if (!result.rels_archive)
        throw std::runtime_error("The disc has no RELS.arc file; this port expects the original GZLE01 rev 0 filesystem.");
    result.cache_key = fingerprint.hex();
    return result;
}
std::string profile_key(const DiscInfo& disc, const std::vector<std::string>& files) {
    starlet::disc::Sha1 sha;
    field(sha, disc.cache_key);
    for (const auto& path : files) {
        field(sha, path);
        if (path.empty()) continue;
        std::ifstream input(path, std::ios::binary);
        if (!input) throw std::runtime_error("Cannot read optional profile: " + path);
        std::array<char, 65536> buf;
        std::size_t size = 0;
        while (input.read(buf.data(), buf.size()) || input.gcount()) {
            size += static_cast<std::size_t>(input.gcount());
            if (size > (32u << 20)) throw std::runtime_error("Optional profile is too large: " + path);
            sha.update(buf.data(), static_cast<std::size_t>(input.gcount()));
        }
        if (!input.eof()) throw std::runtime_error("Error reading optional profile: " + path);
    }
    return sha.hex();
}
void ensure_writable_directory(const std::string& path) {
    std::filesystem::create_directories(path);
    if (!std::filesystem::is_directory(path)) throw std::runtime_error("Not a directory: " + path);
    // mkstemp avoids overwriting any existing file, including on a FAT/exFAT save volume.
    std::string pattern = (std::filesystem::path(path) / ".ww-write-test-XXXXXX").string();
    std::vector<char> name(pattern.begin(), pattern.end()); name.push_back(0);
    const int fd = mkstemp(name.data());
    if (fd < 0) throw std::runtime_error("Directory is not writable: " + path);
    close(fd); unlink(name.data());
}
}
