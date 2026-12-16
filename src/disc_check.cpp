// SPDX-License-Identifier: GPL-3.0-only
#include "disc_validation.hpp"
#include "module_entries.hpp"
#include <starlet/disc/image.hpp>
#include <cstdio>
#include <exception>
int main(int argc, char** argv) {
    if (argc != 2) { std::fprintf(stderr, "Usage: %s DISC.iso|DISC.gcm|DISC.rvz\n", argv[0]); return 2; }
    try {
        const auto info = ww::inspect_disc(argv[1]);
        auto image = starlet::disc::open_disc_image(argv[1]);
        starlet::disc::GameVolume volume(*image);
        const auto entries = gcr::module_entries(volume);
        std::printf("Disc: %s rev %u\nDOL SHA1: %s\nModule-bearing files: %zu (including RELS.arc)\n"
                    "Unique module-to-DOL references: %zu\nDisc cache key: %s\n"
                    "Structure/title check passed; not a full-disc checksum verification.\n",
                    info.id.c_str(), info.revision, info.dol_sha1.c_str(), info.module_files,
                    entries.size(), info.cache_key.c_str());
        return entries.empty() ? 3 : 0;
    } catch (const std::exception& e) { std::fprintf(stderr, "Disc check failed: %s\n", e.what()); return 1; }
}
