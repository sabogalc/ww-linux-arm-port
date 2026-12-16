// SPDX-License-Identifier: GPL-3.0-only
// Test-only declarations of the public SDL2 C ABI, NOT an SDL implementation.
// Allows the isolated input sources to link to the REAL installed SDL2 runtime
// when development headers are absent. Never on a game/frontend include path.
// Verified against libsdl-org/SDL release-2.32.10 public headers; the declarations
// used by production below also exist in Bullseye's SDL 2.0.14.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef uint8_t Uint8;
typedef uint16_t Uint16;
typedef uint32_t Uint32;
typedef int16_t Sint16;
typedef int32_t Sint32;
typedef enum { SDL_FALSE = 0, SDL_TRUE = 1 } SDL_bool;
typedef struct _SDL_Joystick SDL_Joystick;
typedef struct _SDL_GameController SDL_GameController;
typedef Sint32 SDL_JoystickID;
typedef struct { Uint8 data[16]; } SDL_JoystickGUID;
typedef struct { Uint8 major, minor, patch; } SDL_version;
typedef enum { SDL_HINT_DEFAULT, SDL_HINT_NORMAL, SDL_HINT_OVERRIDE } SDL_HintPriority;
typedef enum {
 SDL_CONTROLLER_AXIS_INVALID = -1, SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY,
 SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY,
 SDL_CONTROLLER_AXIS_TRIGGERLEFT, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, SDL_CONTROLLER_AXIS_MAX
} SDL_GameControllerAxis;
typedef enum {
 SDL_CONTROLLER_BUTTON_INVALID = -1, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B,
 SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_BACK,
 SDL_CONTROLLER_BUTTON_GUIDE, SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_LEFTSTICK,
 SDL_CONTROLLER_BUTTON_RIGHTSTICK, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
 SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT,
 SDL_CONTROLLER_BUTTON_DPAD_RIGHT
} SDL_GameControllerButton;
typedef enum {
 SDL_CONTROLLER_BINDTYPE_NONE, SDL_CONTROLLER_BINDTYPE_BUTTON,
 SDL_CONTROLLER_BINDTYPE_AXIS, SDL_CONTROLLER_BINDTYPE_HAT
} SDL_GameControllerBindType;
typedef struct {
 SDL_GameControllerBindType bindType;
 union { int button; int axis; struct { int hat; int hat_mask; } hat; } value;
} SDL_GameControllerButtonBind;
#define SDL_INIT_GAMECONTROLLER 0x00002000u
#define SDL_HINT_GAMECONTROLLERCONFIG "SDL_GAMECONTROLLERCONFIG"
int SDL_InitSubSystem(Uint32 flags);
void SDL_QuitSubSystem(Uint32 flags);
void SDL_GetVersion(SDL_version* version);
const char* SDL_GetHint(const char* name);
SDL_bool SDL_SetHintWithPriority(const char* name, const char* value, SDL_HintPriority priority);
const char* SDL_GetError(void);
void SDL_free(void* memory);
void SDL_LockJoysticks(void);
void SDL_UnlockJoysticks(void);
int SDL_NumJoysticks(void);
SDL_JoystickGUID SDL_JoystickGetDeviceGUID(int index);
void SDL_JoystickGetGUIDString(SDL_JoystickGUID guid, char* text, int size);
const char* SDL_JoystickNameForIndex(int index);
SDL_JoystickID SDL_JoystickInstanceID(SDL_Joystick* joystick);
SDL_JoystickID SDL_JoystickGetDeviceInstanceID(int index);
int SDL_JoystickNumAxes(SDL_Joystick* joystick);
SDL_bool SDL_IsGameController(int index);
SDL_GameController* SDL_GameControllerOpen(int index);
void SDL_GameControllerClose(SDL_GameController* controller);
SDL_Joystick* SDL_GameControllerGetJoystick(SDL_GameController* controller);
SDL_bool SDL_GameControllerGetAttached(SDL_GameController* controller);
const char* SDL_GameControllerName(SDL_GameController* controller);
char* SDL_GameControllerMapping(SDL_GameController* controller);
int SDL_GameControllerAddMapping(const char* mapping);
void SDL_GameControllerUpdate(void);
Sint16 SDL_GameControllerGetAxis(SDL_GameController* controller, SDL_GameControllerAxis axis);
Uint8 SDL_GameControllerGetButton(SDL_GameController* controller, SDL_GameControllerButton button);
SDL_GameControllerButtonBind SDL_GameControllerGetBindForAxis(SDL_GameController* controller, SDL_GameControllerAxis axis);
#ifdef __cplusplus
}
#endif
