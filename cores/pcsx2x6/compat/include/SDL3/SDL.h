/*
 * SystemStation: the names PCSX2's headers take from SDL (Input/SDLInputSource.h, USB/usb-pad/usb-pad-sdl-ff.h), which
 * the PS5's core has no use for: its input comes from the libretro host. No SDL function is declared here.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdint.h>

typedef struct SDL_Joystick SDL_Joystick;
typedef struct SDL_Gamepad SDL_Gamepad;
typedef struct SDL_Haptic SDL_Haptic;
typedef uint32_t SDL_JoystickID;
typedef struct SDL_GamepadAxisEvent SDL_GamepadAxisEvent;
typedef struct SDL_GamepadButtonEvent SDL_GamepadButtonEvent;
typedef struct SDL_JoyAxisEvent SDL_JoyAxisEvent;
typedef struct SDL_JoyButtonEvent SDL_JoyButtonEvent;
typedef struct SDL_JoyHatEvent SDL_JoyHatEvent;
typedef union SDL_Event SDL_Event;
typedef struct SDL_HapticEffect
{
    uint16_t type;
} SDL_HapticEffect;
