// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>
namespace ww {
struct DiscInfo {
    std::string id;
    unsigned revision = 0;
    std::string dol_sha1;
    std::string cache_key;
    std::size_t module_files = 0;
    bool rels_archive = false;
};
// Validates title/revision, reads the executable/FST, and fingerprints module-bearing
// files. This is NOT a full-disc authenticity or bit-perfect dump verification.
DiscInfo inspect_disc(const std::string& path);
std::string profile_key(const DiscInfo&, const std::vector<std::string>& profile_files);
void ensure_writable_directory(const std::string& path);
}
