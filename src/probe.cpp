// SPDX-License-Identifier: GPL-3.0-only
#include "probe.hpp"
#include "controller_mapping.hpp"
#include "starlet/host/controllers.hpp"
#include <SDL.h>
#include <GLES3/gl31.h>
#include <cstdio>
#include <cstring>

int ww_probe(bool windowed) {
    SDL_version v; SDL_GetVersion(&v);
    std::printf("SDL runtime: %u.%u.%u\n", v.major, v.minor, v.patch);
    for (int i = 0; i < SDL_GetNumVideoDrivers(); ++i) std::printf("SDL video backend: %s\n", SDL_GetVideoDriver(i));
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        std::fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError()); return 10;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_Window* w = SDL_CreateWindow("The Legend of Zelda: The Wind Waker - graphics diagnostic", SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED, windowed ? 640 : 0, windowed ? 480 : 0,
        SDL_WINDOW_OPENGL | (windowed ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
    SDL_GLContext context = w ? SDL_GL_CreateContext(w) : nullptr;
    if (!context) {
        std::fprintf(stderr, "Cannot create GLES 3.1 context: %s\nGLES2-only GPUs are unsupported by this renderer.\n", SDL_GetError());
        if (w) SDL_DestroyWindow(w);
        SDL_Quit();
        return 11;
    }
    auto text = [](GLenum n) { const auto* s = glGetString(n); return s ? reinterpret_cast<const char*>(s) : "unknown"; };
    std::printf("Video driver: %s\nGL vendor: %s\nGL renderer: %s\nGL version: %s\nGLSL: %s\n",
                SDL_GetCurrentVideoDriver(), text(GL_VENDOR), text(GL_RENDERER), text(GL_VERSION), text(GL_SHADING_LANGUAGE_VERSION));
    GLint major = 0, minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major); glGetIntegerv(GL_MINOR_VERSION, &minor);
    bool ok = major > 3 || (major == 3 && minor >= 1);
    if (!std::strstr(text(GL_VERSION), "OpenGL ES")) { std::fprintf(stderr, "Expected a GLES context, not desktop GL.\n"); ok = false; }
    if (std::strstr(text(GL_RENDERER), "llvmpipe") || std::strstr(text(GL_RENDERER), "softpipe"))
        std::fprintf(stderr, "WARNING: software renderer; this is not a viable handheld performance test.\n");
    GLuint fbo = 0, color = 0, depth = 0;
    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenTextures(1, &color); glBindTexture(GL_TEXTURE_2D, color);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, 640, 528);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
    glGenRenderbuffers(1, &depth); glBindRenderbuffer(GL_RENDERBUFFER, depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 640, 528);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    std::printf("RGBA8/D24 640x528 framebuffer: 0x%04x\n", status);
    ok = ok && status == GL_FRAMEBUFFER_COMPLETE;
    const char* source = "#version 310 es\nlayout(local_size_x=1) in;\nvoid main() {}\n";
    const GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(shader, 1, &source, nullptr); glCompileShader(shader);
    GLint compiled = 0; glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) { char log[2048] = {}; glGetShaderInfoLog(shader, sizeof(log), nullptr, log); std::fprintf(stderr, "GLSL 310 ES compute compile: %s\n", log); }
    ok = ok && compiled && glGetError() == GL_NO_ERROR;
    glDeleteShader(shader); glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &fbo); glDeleteTextures(1, &color); glDeleteRenderbuffers(1, &depth);
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        auto* controller = SDL_IsGameController(i) ? SDL_GameControllerOpen(i) : nullptr;
        auto* joystick = controller ? SDL_GameControllerGetJoystick(controller) : SDL_JoystickOpen(i);
        std::printf("Input %d: %s; raw axes=%d; buttons=%d; SDL controller=%s\n", i,
                    SDL_JoystickNameForIndex(i) ? SDL_JoystickNameForIndex(i) : "unknown",
                    joystick ? SDL_JoystickNumAxes(joystick) : -1,
                    joystick ? SDL_JoystickNumButtons(joystick) : -1, controller ? "yes" : "no");
        if (controller) {
            char* mapping = SDL_GameControllerMapping(controller);
            auto replacement = ww::configure_controller(mapping, SDL_JoystickNumAxes(joystick));
            if (!replacement.empty())
                starlet::host::apply_controller_mapping(controller, replacement,
                    [](const char* line) { std::printf("%s\n", line); });
            SDL_free(mapping);
            mapping = controller ? SDL_GameControllerMapping(controller) : nullptr;
            std::printf("Input %d mapping: %s\n", i, mapping ? mapping : "unavailable");
            SDL_free(mapping);
            if (controller) SDL_GameControllerClose(controller);
        } else if (joystick) SDL_JoystickClose(joystick);
    }
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
        std::printf("Audio driver: %s; output devices: %d\n", SDL_GetCurrentAudioDriver(), SDL_GetNumAudioDevices(0));
    } else std::fprintf(stderr, "Audio initialization warning: %s\n", SDL_GetError());
    SDL_GL_DeleteContext(context); SDL_DestroyWindow(w); SDL_Quit();
    std::printf("Basic GLES 3.1 probe: %s. This does not verify gameplay, audio output, or full Starlet compatibility.\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 12;
}
