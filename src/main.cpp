// WW application (updated 2026-12-15), structured after the supplied Luigi's Mansion frontend example.
// SPDX-License-Identifier: GPL-3.0-only
#include "gcrt/frontend.hpp"
#include "disc_validation.hpp"
#include "probe.hpp"
#include "controller_mapping.hpp"
#include "face_buttons.hpp"
#include "ww_build.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <string>
#include <vector>

namespace {
std::string env(const char* name) { const char* v = std::getenv(name); return v ? v : ""; }
void version() {
    std::printf("The Legend of Zelda: The Wind Waker - Linux ARM %s\nSource/build identity: %s\nCompiler: %s\n"
                "Gekko: 9b487ec4915cb4ff54101834b9f447209d6c1dbc\n"
                "Starlet: 0.5.0 / 9235dd0307e2fc8b15b2158cf40b4738e4c00417\n"
                "Runtime: Linux AArch64 / SDL2 / OpenGL ES 3.1\n", WW_VERSION, WW_SOURCE_ID, WW_COMPILER);
}
}
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0); setvbuf(stderr, nullptr, _IOLBF, 0);
    if (argc == 2 && std::strcmp(argv[1], "--version") == 0) { version(); return 0; }
    if (argc >= 2 && std::strcmp(argv[1], "--diagnose") == 0) {
        version();
        try { std::puts(ww::face_button_description(ww::face_buttons_by_name())); ww::prepare_controller_mappings(); return ww_probe(argc == 3 && std::strcmp(argv[2], "--windowed") == 0); }
        catch (const std::exception& e) { std::fprintf(stderr, "Input initialization failed: %s\n", e.what()); return 1; }
    }
    if (argc < 4) {
        std::fprintf(stderr, "Usage: %s DISC SAVES CACHE [--windowed] [--seconds N] [--profile] [frontend options]\n"
                             "       %s --diagnose [--windowed]\n       %s --version\n", argv[0], argv[0], argv[0]);
        return 2;
    }
    try {
        version();
        const auto disc = ww::inspect_disc(argv[1]);
        const std::string symbols = env("WW_SYMBOLS"), config = env("WW_CONFIG");
        const std::string key = ww::profile_key(disc, {symbols, config});
        const auto cache = (std::filesystem::path(argv[3]) / WW_SOURCE_ID / key).string();
        ww::ensure_writable_directory(argv[2]); ww::ensure_writable_directory(cache);
        std::printf("Disc: %s rev %u; DOL SHA1 %s\nModule-bearing files: %zu\nSaves: %s\nCache: %s\n",
                    disc.id.c_str(), disc.revision, disc.dol_sha1.c_str(), disc.module_files, argv[2], cache.c_str());
        std::printf("Profile: %s; configuration: %s\n", symbols.empty() ? "automatic function discovery" : symbols.c_str(),
                    config.empty() ? "automatic SDK matching" : config.c_str());
        // No guessed WW addresses, no LM configuration, no frame-skipping or timing patches.
        // 480 is the NTSC visible EFB height; Starlet retains the lower strip to row 527.
        gcrt::GameInfo game{"The Legend of Zelda: The Wind Waker", 480, {},
                            symbols.empty() ? nullptr : symbols.c_str(), config.empty() ? nullptr : config.c_str()};
        game.controller_mapping = ww::configure_controller;
        game.face_buttons_by_name = ww::face_buttons_by_name();
        std::puts(ww::face_button_description(game.face_buttons_by_name));
        std::vector<char*> args(argv, argv + argc);
        args[3] = const_cast<char*>(cache.c_str()); args.push_back(nullptr);
        ww::prepare_controller_mappings();
        return gcrt::run_frontend(game, argc, args.data());
    } catch (const std::exception& e) {
        std::fprintf(stderr, "WW startup failed: %s\n", e.what()); return 1;
    }
}
