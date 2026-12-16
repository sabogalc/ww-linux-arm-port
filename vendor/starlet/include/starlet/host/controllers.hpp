#pragma once

#include "starlet/host/pad.hpp"

#include <functional>
#include <memory>
#include <string>

struct _SDL_GameController;

namespace starlet::host {

// The handheld's SDL game controllers. SDL reads the firmware's mappings from
// SDL_GAMECONTROLLERCONFIG, which PortMaster sets, when the subsystem starts; a joystick
// without a mapping is reported and left closed.
//
// Slots fill with controllers in SDL's device order; a removed controller leaves its slot
// empty until another arrives. update() runs on the thread that pumps SDL's events; state()
// may run on any thread.
class Controllers {
public:
    // A line for the port's log: an opened or removed controller, or joysticks without a mapping.
    using Log = std::function<void(const char* line)>;

    // slots: how many controllers the game reads, 1 to 4.
    // WW r2 (2026-12-15): optional mapping policy, called on attach/reconnect.
    // Empty return keeps the original; no global firmware database is changed.
    using Mapping = std::function<std::string(const char* mapping, int raw_axes)>;
    explicit Controllers(unsigned slots = 1, Log log = nullptr, Mapping mapping = nullptr);
    ~Controllers();
    Controllers(const Controllers&) = delete;
    Controllers& operator=(const Controllers&) = delete;

    // Updates SDL's controller state, handles controllers added and removed, and samples
    // every slot.
    void update();
    // The latest sample; disconnected for an empty slot or one past slots.
    Gamepad state(unsigned slot) const;
    unsigned slots() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// WW r2.1 (2026-12-16): apply a per-device mapping, then reopen the controller
// by instance ID. SDL may add a CRC-specific mapping without remapping an already
// open generic handle. On a reopen failure controller becomes null. The caller
// owns the returned handle. Call on the SDL input/event thread, before sampling.
// True means both requested camera bindings were read back and verified; it does
// not certify that the physical stick produces events.
bool apply_controller_mapping(_SDL_GameController*& controller, const std::string& mapping,
                              Controllers::Log log = nullptr);

}
