#include "starlet/host/controllers.hpp"

#include <SDL.h>

#include <array>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <string>

#if defined(__ELF__)
// sbc-port-overlay's "Face buttons" option; absent unless the port links the overlay.
extern "C" uint32_t spo_face_button(uint32_t) __attribute__((weak));
#endif

namespace starlet::host {
namespace {

unsigned face_mapped(unsigned button) {
#if defined(__ELF__)
    if (spo_face_button) return unsigned(spo_face_button(button));
#endif
    return button;
}

constexpr unsigned max_slots = 4;

// SDL's mapping text may reorder metadata or append a CRC field. Compare camera
// bindings by name rather than comparing the complete mapping string.
std::string mapping_field(const std::string& text, const std::string& key) {
    const auto first = text.find(',');
    const auto second = first == std::string::npos ? first : text.find(',', first + 1);
    if (second == std::string::npos) return {};
    std::string value;
    for (std::size_t pos = second + 1; pos < text.size();) {
        const auto end = text.find(',', pos);
        const auto item = text.substr(pos, end == std::string::npos ? end : end - pos);
        const auto colon = item.find(':');
        if (colon != std::string::npos && item.substr(0, colon) == key)
            value = item.substr(colon + 1);
        if (end == std::string::npos) break;
        pos = end + 1;
    }
    return value;
}

struct JoystickLock {
    JoystickLock() { SDL_LockJoysticks(); }
    ~JoystickLock() { SDL_UnlockJoysticks(); }
    JoystickLock(const JoystickLock&) = delete;
    JoystickLock& operator=(const JoystickLock&) = delete;
};

bool bound(SDL_GameController* controller, SDL_GameControllerAxis axis) {
    return SDL_GameControllerGetBindForAxis(controller, axis).bindType != SDL_CONTROLLER_BINDTYPE_NONE;
}

Gamepad sample(SDL_GameController* controller) {
    Gamepad pad;
    pad.connected = true;
    for (unsigned i = 0; i <= unsigned(Input::dpad_right); ++i)
        if (SDL_GameControllerGetButton(controller, SDL_GameControllerButton(face_mapped(i)))) pad.buttons |= bit(Input(i));
    pad.left_x = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
    pad.left_y = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
    pad.right_x = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTX);
    pad.right_y = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTY);
    pad.left_trigger = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
    pad.right_trigger = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
    // Read each sample: SDL can remap an open controller.
    pad.left_stick_bound = bound(controller, SDL_CONTROLLER_AXIS_LEFTX) && bound(controller, SDL_CONTROLLER_AXIS_LEFTY);
    pad.right_stick_bound = bound(controller, SDL_CONTROLLER_AXIS_RIGHTX) && bound(controller, SDL_CONTROLLER_AXIS_RIGHTY);
    return pad;
}

}

// WW r2.1 (2026-12-16): SDL AddMapping may succeed without changing the
// current handle: adding a CRC-specific entry does not refresh a generic entry's
// users. Reopening resolves the new entry. Never report success from its return
// code alone, and never substitute another device if this one disappears.
bool apply_controller_mapping(SDL_GameController*& controller, const std::string& requested,
                              Controllers::Log log) {
    const auto say = [&](const std::string& message) { if (log) log(message.c_str()); };
    if (!controller || requested.empty()) return false;
    const JoystickLock lock;
    SDL_Joystick* joystick = SDL_GameControllerGetJoystick(controller);
    const SDL_JoystickID instance = SDL_JoystickInstanceID(joystick);
    const int added = SDL_GameControllerAddMapping(requested.c_str());
    if (added < 0) {
        say(std::string("WARNING: controller mapping update failed: ") + SDL_GetError());
        return false;
    }
    SDL_GameControllerClose(controller);
    controller = nullptr;
    for (int index = 0; index < SDL_NumJoysticks(); ++index) {
        if (SDL_JoystickGetDeviceInstanceID(index) == instance) {
            controller = SDL_GameControllerOpen(index);
            break;
        }
    }
    if (!controller) {
        say(std::string("WARNING: controller disappeared or could not reopen after mapping update: ") + SDL_GetError());
        return false;
    }
    char* text = SDL_GameControllerMapping(controller);
    const std::string effective = text ? text : "";
    SDL_free(text);
    const std::string x = mapping_field(effective, "rightx");
    const std::string y = mapping_field(effective, "righty");
    const bool verified = !x.empty() && !y.empty() &&
        x == mapping_field(requested, "rightx") && y == mapping_field(requested, "righty") &&
        bound(controller, SDL_CONTROLLER_AXIS_RIGHTX) && bound(controller, SDL_CONTROLLER_AXIS_RIGHTY);
    if (verified) {
        say("Controller: camera bindings verified after reopen: rightx=" + x + ", righty=" + y);
    } else {
        say("WARNING: camera mapping NOT verified after reopen; requested rightx=" +
            mapping_field(requested, "rightx") + ", righty=" + mapping_field(requested, "righty") +
            "; active rightx=" + x + ", righty=" + y +
            ". Check mapping priority and raw-axis availability; no camera success is assumed.");
    }
    return verified;
}

struct Controllers::Impl {
    unsigned slots = 1;
    Log log;
    Mapping mapping_policy; // WW r2, 2026-12-15: port-owned controller policy.
    std::array<SDL_GameController*, max_slots> open{};
    mutable std::mutex mutex;
    std::array<Gamepad, max_slots> latest{};
    // The joystick count last reported without a mapping; -1 once a controller opens.
    int reported_unmapped = -1;

    void say(const std::string& line) const {
        if (log) log(line.c_str());
    }

    bool is_open(SDL_JoystickID id) const {
        for (unsigned slot = 0; slot < slots; ++slot)
            if (open[slot] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(open[slot])) == id) return true;
        return false;
    }

    // GUID and name of each joystick, for an SDL_GAMECONTROLLERCONFIG line. Mappings carry
    // GUIDs without the CRC that newer SDL keeps in bytes 2 and 3.
    void report_unmapped() {
        const int count = SDL_NumJoysticks();
        if (count == reported_unmapped) return;
        reported_unmapped = count;
        std::string joysticks;
        for (int i = 0; i < count; ++i) {
            SDL_JoystickGUID id = SDL_JoystickGetDeviceGUID(i);
            id.data[2] = id.data[3] = 0;
            char guid[33];
            SDL_JoystickGetGUIDString(id, guid, sizeof guid);
            const char* name = SDL_JoystickNameForIndex(i);
            joysticks += std::string(i ? ", " : ": ") + guid + " " + (name ? name : "unnamed");
        }
        say("Controller: none of " + std::to_string(count) + " joysticks has an SDL mapping" + joysticks);
    }

    void attach() {
        const int count = SDL_NumJoysticks();
        for (int index = 0; index < count; ++index) {
            unsigned slot = 0;
            while (slot < slots && open[slot]) ++slot;
            if (slot == slots) return;
            if (!SDL_IsGameController(index) || is_open(SDL_JoystickGetDeviceInstanceID(index))) continue;
            SDL_GameController* controller = SDL_GameControllerOpen(index);
            if (!controller) {
                const char* name = SDL_JoystickNameForIndex(index);
                say(std::string("Controller: cannot open ") + (name ? name : "unnamed") + ": " + SDL_GetError());
                continue;
            }
            open[slot] = controller;
            char* mapping = SDL_GameControllerMapping(controller);
            // WW r2, 2026-12-15: apply a capability-based policy after SDL has
            // resolved environment/database mappings, also on hotplug.
            if (mapping_policy && mapping) {
                const int axes = SDL_JoystickNumAxes(SDL_GameControllerGetJoystick(controller));
                const auto replacement = mapping_policy(mapping, axes);
                if (!replacement.empty() && replacement != mapping) {
                    // Replacing the handle is essential for generic -> CRC-specific
                    // mappings. Both the slot and local pointer must follow it.
                    apply_controller_mapping(controller, replacement, log);
                    open[slot] = controller;
                    SDL_free(mapping);
                    mapping = controller ? SDL_GameControllerMapping(controller) : nullptr;
                }
            }
            if (!controller) { SDL_free(mapping); continue; }
            const char* name = SDL_GameControllerName(controller);
            say("Controller " + std::to_string(slot + 1) + ": " + (mapping ? mapping : name ? name : "unnamed"));
            SDL_free(mapping);
        }
    }

    void update() {
        SDL_GameControllerUpdate();
        for (unsigned slot = 0; slot < slots; ++slot)
            if (open[slot] && !SDL_GameControllerGetAttached(open[slot])) {
                SDL_GameControllerClose(open[slot]);
                open[slot] = nullptr;
                say("Controller " + std::to_string(slot + 1) + ": removed");
            }
        attach();
        bool any = false;
        std::array<Gamepad, max_slots> sampled{};
        for (unsigned slot = 0; slot < slots; ++slot)
            if (open[slot]) {
                sampled[slot] = sample(open[slot]);
                any = true;
            }
        if (any) reported_unmapped = -1;
        else report_unmapped();
        std::lock_guard<std::mutex> lock(mutex);
        latest = sampled;
    }
};

Controllers::Controllers(unsigned slots, Log log, Mapping mapping) : impl_(std::make_unique<Impl>()) {
    if (slots < 1 || slots > max_slots) throw std::invalid_argument("controllers: 1 to 4 slots");
    impl_->slots = slots;
    impl_->log = std::move(log);
    impl_->mapping_policy = std::move(mapping);
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0)
        throw std::runtime_error(std::string("SDL game controllers: ") + SDL_GetError());
}

Controllers::~Controllers() {
    for (SDL_GameController* controller : impl_->open)
        if (controller) SDL_GameControllerClose(controller);
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
}

void Controllers::update() { impl_->update(); }

Gamepad Controllers::state(unsigned slot) const {
    if (slot >= impl_->slots) return {};
    std::lock_guard<std::mutex> lock(impl_->mutex);
    return impl_->latest[slot];
}

unsigned Controllers::slots() const noexcept { return impl_->slots; }

}
