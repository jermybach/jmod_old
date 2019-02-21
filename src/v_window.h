#ifndef __V_WINDOW_H
#define __V_WINDOW_H

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <SDL2/SDL.h>

void V_InitWindow(void);
void V_ShutdownWindow(void);

void V_Think(void);

void V_SwapPresent(void);

extern int gV_WindowWidth;
extern int gV_WindowHeight;
extern SDL_Window* gv_Window;
extern double deltaTime;

#ifdef __cplusplus
}
#endif

#endif//__JM_MAIN_H