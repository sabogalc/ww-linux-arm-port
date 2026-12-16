// WW r1 addition. Bounded Yaz0/RARC readers for module discovery, not a game extractor.
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace gcr::archive {
constexpr std::size_t max_archive_bytes = 128u << 20;
constexpr std::size_t max_members = 8192;
struct Member { std::string name; std::size_t offset; std::size_t length; };
inline std::uint32_t u32(const std::uint8_t* p) {
    return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) |
           (std::uint32_t(p[2]) << 8) | std::uint32_t(p[3]);
}
inline bool range(std::size_t off, std::size_t length, std::size_t size) {
    return off <= size && length <= size - off;
}
inline bool magic(const std::uint8_t* p, std::size_t size, const char* tag) {
    return size >= 4 && std::memcmp(p, tag, 4) == 0;
}
inline bool suffix(const std::string& name, const std::string& end) {
    if (name.size() < end.size()) return false;
    return std::equal(end.begin(), end.end(), name.end() - end.size(), [](char a, char b) {
        return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
    });
}
// Empty output on failure; limits prevent a corrupt header from requesting huge allocations.
// Overlapping back-references are intentional. No scanning for magic or guessed offsets.
inline bool yaz0(const std::uint8_t* p, std::size_t size, std::vector<std::uint8_t>& out,
                 std::size_t limit, std::string& error) {
    out.clear();
    auto bad = [&](const char* why) { out.clear(); error = why; return false; };
    if (size < 16 || !magic(p, size, "Yaz0")) return bad("missing/truncated Yaz0 header");
    const std::size_t wanted = u32(p + 4);
    if (wanted > limit) return bad("Yaz0 output exceeds size limit");
    // The maximum run is 273 bytes from at least three input bytes. This loose bound
    // also catches absurd declarations before allocating; it cannot reject a valid stream.
    if (wanted && (size <= 16 || (wanted - 1) / 273 >= size - 16))
        return bad("impossible Yaz0 expansion ratio");
    std::vector<std::uint8_t> result;
    result.reserve(wanted);
    std::size_t pos = 16;
    while (result.size() < wanted) {
        if (pos >= size) return bad("truncated Yaz0 flags");
        const unsigned flags = p[pos++];
        for (int bit = 7; bit >= 0 && result.size() < wanted; --bit) {
            if (flags & (1u << bit)) {
                if (pos >= size) return bad("truncated Yaz0 literal");
                result.push_back(p[pos++]);
            } else {
                if (!range(pos, 2, size)) return bad("truncated Yaz0 back-reference");
                const unsigned a = p[pos++], b = p[pos++];
                const std::size_t distance = ((a & 15) << 8 | b) + 1;
                std::size_t count = a >> 4;
                if (count == 0) {
                    if (pos >= size) return bad("truncated Yaz0 long run");
                    count = p[pos++] + 18;
                } else count += 2;
                if (distance > result.size()) return bad("Yaz0 back-reference before output");
                if (count > wanted - result.size()) return bad("Yaz0 run exceeds declared output");
                while (count--) result.push_back(result[result.size() - distance]);
            }
        }
    }
    out.swap(result); error.clear(); return true;
}
// The offsets in RARC's info block and the data offset in its header are relative to
// header_length (normally 0x20). A file entry stores flags in its top byte and a 24-bit
// string-table offset in the other three bytes. Directories are not traversed or extracted.
inline bool rarc(const std::uint8_t* p, std::size_t size, std::vector<Member>& out, std::string& error) {
    out.clear();
    auto bad = [&](const char* why) { out.clear(); error = why; return false; };
    if (size < 0x40 || !magic(p, size, "RARC")) return bad("missing/truncated RARC header");
    const std::size_t declared = u32(p + 4), head = u32(p + 8);
    if (size > max_archive_bytes || declared > size || declared < 0x40 || head < 0x20 || !range(head, 0x20, declared))
        return bad("invalid RARC lengths");
    const std::size_t data_rel = u32(p + 12), data_len = u32(p + 16);
    if (!range(head, data_rel, declared)) return bad("invalid RARC data offset");
    const std::size_t data = head + data_rel;
    if (!range(data, data_len, declared)) return bad("invalid RARC data length");
    const auto* info = p + head;
    const std::size_t nodes = u32(info), nodes_rel = u32(info + 4);
    const std::size_t count = u32(info + 8), entries_rel = u32(info + 12);
    const std::size_t strings_len = u32(info + 16), strings_rel = u32(info + 20);
    if (!nodes || nodes > max_members || count > max_members ||
        !range(head, nodes_rel, declared) || !range(head + nodes_rel, nodes * 16, declared) ||
        !range(head, entries_rel, declared) || !range(head + entries_rel, count * 20, declared) ||
        !range(head, strings_rel, declared) || !range(head + strings_rel, strings_len, declared))
        return bad("RARC metadata outside archive or excessive entry count");
    const std::size_t strings = head + strings_rel;
    std::vector<Member> members;
    for (std::size_t i = 0; i < count; ++i) {
        const auto* e = p + head + entries_rel + i * 20;
        const std::uint32_t word = u32(e + 4);
        const unsigned flags = word >> 24;
        if ((flags & 2) || !(flags & 1)) continue;
        const std::size_t name_off = word & 0xFFFFFF;
        if (name_off >= strings_len) return bad("RARC member name outside string table");
        const char* name = reinterpret_cast<const char*>(p + strings + name_off);
        const void* end = std::memchr(name, 0, std::min<std::size_t>(strings_len - name_off, 1025));
        if (!end) return bad("unterminated RARC member name");
        const std::size_t n = static_cast<const char*>(end) - name;
        if (n > 1024) return bad("RARC member name too long");
        const std::string filename(name, n);
        if (!suffix(filename, ".rel") && !suffix(filename, ".rel.LZ")) continue;
        const std::size_t off = u32(e + 8), len = u32(e + 12);
        if (!range(off, len, data_len)) return bad("RARC module outside data region");
        members.push_back({filename, data + off, len});
    }
    out.swap(members); error.clear(); return true;
}
} // namespace gcr::archive
