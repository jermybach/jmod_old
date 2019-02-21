#ifndef __I_INPUT_H
#define __I_INPUT_H

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <SDL2/SDL.h>
#include <stdint.h>
#include "linmath.h"

enum ButtonState {
    ButtonState_UP,
    ButtonState_PRESSED,
    ButtonState_DOWN,
    ButtonState_RELEASED,
};

void I_InitInput(void);
void I_ShutdownInput(void);

struct ControllerState_s {
    SDL_GameController* joystick;

    float analog_sticks[4]; // 0-1 left stick, 2-3 right
    uint8_t Button_LStick;
    uint8_t Button_RStick;
    float triggers[2]; // right trigger, left trigger

    uint8_t Button_A;
    uint8_t Button_B;
    uint8_t Button_X;
    uint8_t Button_Y;
    uint8_t Button_LBumper;
    uint8_t Button_RBumper;
    uint8_t Button_Start;
    uint8_t Button_Select;

    uint8_t dpad;
};

struct keybind_s {
    uint8_t keycode;
    void (*fnptr)(uint8_t key, void* user_data);
};

struct controllerinputbind_s {
    uint8_t input_button; // including joystick axis
    void(*fnptr)(uint8_t input_button, void* user_data);
};

extern uint8_t KeyStates[SDL_NUM_SCANCODES];
extern struct ControllerState_s controllers[4];

#ifdef __cplusplus
}
#endif

#endif