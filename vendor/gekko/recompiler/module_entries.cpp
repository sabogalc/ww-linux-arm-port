#include "module_entries.hpp"
#include "module_archive.hpp"

#include "starlet/disc/fst.hpp"
#include "starlet/disc/image.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <exception>
#include <string>

namespace gcr {

namespace {

std::uint32_t be32(const std::uint8_t* p) { return std::uint32_t(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

bool ends_with(const std::string& name, const char* suffix) {
    const std::string s(suffix);
    if (name.size() < s.size()) return false;
    return std::equal(s.begin(), s.end(), name.end() - static_cast<std::ptrdiff_t>(s.size()),
                      [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b)); });
}

constexpr std::uint8_t kRelocAddr32 = 1, kRelocAddr16Lo = 4, kRelocAddr16Hi = 5, kRelocAddr16Ha = 6;
constexpr std::uint8_t kRelocRel24 = 10, kRelocEnd = 203;
// The most one input byte can unpack to: an LZ11 run of 0x10110 bytes from a 4-byte token.
constexpr std::size_t kMaxLzRatio = 0x4100;

} // namespace

bool lz_decompress(const std::uint8_t* data, std::size_t size, std::vector<std::uint8_t>& out) {
    out.clear();
    if (size < 4 || (data[0] != 0x10 && data[0] != 0x11)) return false;
    const bool lz11 = data[0] == 0x11;
    std::size_t length = data[1] | data[2] << 8 | data[3] << 16, p = 4;
    if (length == 0) {
        if (size < 8) return false;
        length = data[4] | data[5] << 8 | data[6] << 16 | std::size_t(data[7]) << 24;
        p = 8;
    }
    if (length > kMaxModuleBytes || length > size * kMaxLzRatio) return false;
    while (out.size() < length) {
        if (p >= size) return false;
        const std::uint8_t flags = data[p++];
        for (int bit = 7; bit >= 0 && out.size() < length; --bit) {
            if (!(flags >> bit & 1)) {
                if (p >= size) return false;
                out.push_back(data[p++]);
                continue;
            }
            if (p + 1 >= size) return false;
            std::size_t count, distance;
            const unsigned kind = data[p] >> 4;
            if (!lz11) {
                count = kind + 3;
                distance = ((data[p] & 0xF) << 8 | data[p + 1]) + 1;
                p += 2;
            } else if (kind == 0) {
                if (p + 2 >= size) return false;
                count = ((data[p] & 0xF) << 4 | data[p + 1] >> 4) + 0x11;
                distance = ((data[p + 1] & 0xF) << 8 | data[p + 2]) + 1;
                p += 3;
            } else if (kind == 1) {
                if (p + 3 >= size) return false;
                count = ((data[p] & 0xF) << 12 | data[p + 1] << 4 | data[p + 2] >> 4) + 0x111;
                distance = ((data[p + 2] & 0xF) << 8 | data[p + 3]) + 1;
                p += 4;
            } else {
                count = kind + 1;
                distance = ((data[p] & 0xF) << 8 | data[p + 1]) + 1;
                p += 2;
            }
            if (distance > out.size()) return false;
            for (; count && out.size() < length; --count) out.push_back(out[out.size() - distance]);
        }
    }
    return true;
}

bool rel_module_entries(const std::uint8_t* rel, std::size_t size, std::vector<ModuleEntry>& out) {
    if (size < 0x40) return false;
    const std::uint32_t sections = be32(rel + 0xC), version = be32(rel + 0x1C);
    const std::uint32_t imports = be32(rel + 0x28), import_size = be32(rel + 0x2C);
    if (be32(rel + 4) || be32(rel + 8) || !sections || sections > 255 || version < 1 || version > 3) return false;
    if (import_size % 8 || imports > size || import_size > size - imports) return false;
    // Imports may share or overlap relocation lists: each relocation is read once.
    std::vector<bool> read(size);
    for (std::uint32_t i = 0; i < import_size; i += 8) {
        if (be32(rel + imports + i) != 0) continue;
        for (std::size_t r = be32(rel + imports + i + 4); r + 8 <= size && !read[r]; r += 8) {
            read[r] = true;
            const std::uint8_t type = rel[r + 2];
            const std::uint32_t target = be32(rel + r + 4);
            if (type == kRelocEnd) break;
            if (type == kRelocRel24) out.push_back({target, true});
            else if (type == kRelocAddr32 || type == kRelocAddr16Lo || type == kRelocAddr16Hi || type == kRelocAddr16Ha)
                out.push_back({target, false});
        }
    }
    return true;
}

// WW r1: decode only the container and each REL needed for relocation discovery.
// The guest game still performs its own decompression and OSLink at runtime.
bool rel_archive_entries(const std::uint8_t* data, std::size_t size,
                         std::vector<ModuleEntry>& out, std::string& error) {
    if (size > archive::max_archive_bytes) { error = "archive exceeds size limit"; return false; }
    std::vector<std::uint8_t> expanded;
    if (archive::magic(data, size, "Yaz0")) {
        if (!archive::yaz0(data, size, expanded, archive::max_archive_bytes, error)) return false;
        data = expanded.data(); size = expanded.size();
    }
    std::vector<archive::Member> members;
    if (!archive::rarc(data, size, members, error)) return false;
    std::vector<ModuleEntry> pending;
    std::size_t total = 0;
    for (const auto& member : members) {
        const auto* rel = data + member.offset;
        std::size_t length = member.length;
        if (length > kMaxModuleBytes) { error = member.name + ": module too large"; return false; }
        std::vector<std::uint8_t> plain;
        if (archive::magic(rel, length, "Yaz0")) {
            if (!archive::yaz0(rel, length, plain, kMaxModuleBytes, error)) {
                error = member.name + ": " + error; return false;
            }
            rel = plain.data(); length = plain.size();
        } else if (archive::suffix(member.name, ".rel.LZ")) {
            if (!lz_decompress(rel, length, plain)) { error = member.name + ": invalid LZ module"; return false; }
            rel = plain.data(); length = plain.size();
        }
        if (length > (256u << 20) - total) { error = "archive module expansion budget exceeded"; return false; }
        total += length;
        if (!rel_module_entries(rel, length, pending)) { error = member.name + ": invalid REL"; return false; }
    }
    out.insert(out.end(), pending.begin(), pending.end());
    std::fprintf(stderr, "modules: RARC scanned %zu REL members, %zu references\n", members.size(), pending.size());
    return true;
}

std::vector<ModuleFile> module_files(starlet::disc::GameVolume& volume) {
    const starlet::disc::FileTable table(volume.fst(), volume.shift());
    std::vector<ModuleFile> files;
    for (std::uint32_t n = 0; n < table.size(); ++n) {
        const starlet::disc::FstEntry& e = table.entry(n);
        if (e.directory) continue;
        const bool packed = ends_with(e.name, ".rel.LZ");
        const bool is_archive = e.name.size() == 8 && ends_with(e.name, "RELS.arc");
        if (packed || ends_with(e.name, ".rel") || is_archive)
            files.push_back({table.path(n), e.offset, e.length, packed, is_archive});
    }
    return files;
}

std::vector<std::uint8_t> module_key(const std::vector<ModuleFile>& files) {
    std::vector<std::uint8_t> key;
    if (!files.empty()) {
        const char version[] = "ww-rarc-yaz0-v1";
        key.insert(key.end(), version, version + sizeof(version));
    }
    for (const ModuleFile& f : files) {
        key.insert(key.end(), f.path.begin(), f.path.end());
        key.push_back(0);
        key.push_back(f.archive ? 2 : f.packed ? 1 : 0);
        for (int shift = 56; shift >= 0; shift -= 8) key.push_back(static_cast<std::uint8_t>(f.offset >> shift));
        for (int shift = 24; shift >= 0; shift -= 8) key.push_back(static_cast<std::uint8_t>(f.length >> shift));
    }
    return key;
}

std::vector<ModuleEntry> module_entries(starlet::disc::GameVolume& volume, const std::vector<ModuleFile>& files) {
    std::vector<ModuleEntry> entries;
    std::vector<std::uint8_t> bytes, plain;
    for (const ModuleFile& f : files) {
        const char* problem = nullptr;
        try {
            if (f.length > (f.archive ? archive::max_archive_bytes : kMaxModuleBytes)) {
                problem = "too large";
            } else {
                bytes.resize(f.length);
                volume.read(f.offset, bytes.data(), bytes.size());
                std::string detail;
                if (f.archive) {
                    if (!rel_archive_entries(bytes.data(), bytes.size(), entries, detail)) {
                        // Fail loudly: silently omitting an entire WW archive can create a broken cache.
                        throw starlet::disc::DiscError("module archive " + f.path + ": " + detail);
                    }
                } else if (archive::magic(bytes.data(), bytes.size(), "Yaz0")) {
                    if (!archive::yaz0(bytes.data(), bytes.size(), plain, kMaxModuleBytes, detail)) problem = "bad Yaz0 data";
                    else if (!rel_module_entries(plain.data(), plain.size(), entries)) problem = "not a REL";
                } else if (f.packed && !lz_decompress(bytes.data(), bytes.size(), plain)) problem = "bad LZ data";
                else if (!rel_module_entries(f.packed ? plain.data() : bytes.data(), f.packed ? plain.size() : bytes.size(), entries))
                    problem = "not a REL";
            }
        } catch (const std::exception& e) {
            if (f.archive) throw;
            std::fprintf(stderr, "modules: %s skipped: %s\n", f.path.c_str(), e.what());
            continue;
        }
        if (problem && f.archive) throw starlet::disc::DiscError("module archive " + f.path + ": " + problem);
        if (problem) std::fprintf(stderr, "modules: %s skipped: %s\n", f.path.c_str(), problem);
    }
    std::sort(entries.begin(), entries.end(), [](const ModuleEntry& a, const ModuleEntry& b) {
        return a.address != b.address ? a.address < b.address : a.call > b.call;
    });
    entries.erase(std::unique(entries.begin(), entries.end(),
                              [](const ModuleEntry& a, const ModuleEntry& b) { return a.address == b.address; }),
                  entries.end());
    return entries;
}

std::vector<ModuleEntry> module_entries(starlet::disc::GameVolume& volume) {
    return module_entries(volume, module_files(volume));
}

} // namespace gcr
