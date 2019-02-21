#include "v_window.h"
#include "config.h"
#include <SDL2/SDL.h>

#include "jm_main.h"
#include "i_input.h"
#include <stdint.h>

#include "i_args.h"

SDL_Window* gv_Window;

#ifdef __USE_GL_RENDERER
SDL_GLContext gv_glContext;
#endif

int gV_WindowWidth;
int gV_WindowHeight;

Uint64 NOW;
Uint64 THEN = 0;
double deltaTime;

void V_InitWindow(void)
{
    SDL_Init(SDL_INIT_EVERYTHING);

    /* Input is window/platform specific, so just handle init here */
    uint32_t joystick_count = 0;
    for (; joystick_count < SDL_NumJoysticks(); joystick_count++) {
        controllers[joystick_count].joystick = SDL_GameControllerOpen(joystick_count);
        if (controllers[joystick_count].joystick != NULL) Printf("Initialized Controller %d", joystick_count);
        else { Printf("An unknown error occured while opening controller %d", joystick_count); continue;}
    }

    uint32_t WindowFlags = 0;

#ifdef __USE_GL_RENDERER
    WindowFlags |= SDL_WINDOW_OPENGL;
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
//    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
//    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 1);
#elif __USE_VK_RENDERER
    WindowFlags |= SDL_WINDOW_VULKAN;
#endif
    if (I_CheckArg("--fullscreen") != 0) {
        WindowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }

    gv_Window = SDL_CreateWindow("Jeremysmod", 
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
        1366, 768, 
        WindowFlags);

#ifdef __USE_GL_RENDERER
    gv_glContext = SDL_GL_CreateContext(gv_Window);
    if (!gv_glContext) exit(-1);
    SDL_GL_MakeCurrent(gv_Window, gv_glContext);
#endif

    SDL_GetWindowSize(gv_Window, &gV_WindowWidth, &gV_WindowHeight);

    NOW = SDL_GetPerformanceCounter();
}

void V_ShutdownWindow(void)
{
#ifdef __USE_GL_RENDERER
    SDL_GL_DeleteContext(gv_glContext);
#endif

    SDL_DestroyWindow(gv_Window);

    for (int i; i < SDL_NumJoysticks(); i++) {
        SDL_GameControllerClose(controllers[i].joystick);
    }
    SDL_Quit();
}

const double MAX_FPS = 144.f;
double waitTime = 0.0f;

void V_Think(void)
{

    THEN = NOW;
    NOW = SDL_GetPerformanceCounter();

    deltaTime = (double)((NOW - THEN) * 1000 / (double)SDL_GetPerformanceFrequency());
    if ((1000.f / deltaTime) >= MAX_FPS) {
        waitTime = deltaTime * 0.25;
    }
    else if ((1000.f / deltaTime) - 4) {
        waitTime = 0;
    }

    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        
        switch (e.type) {
            case SDL_QUIT:
            JM_Quit();
            break;
            case SDL_KEYDOWN:
                {
                    KeyStates[e.key.keysym.scancode] = 1;
                }
            break;
            case SDL_KEYUP:
                {
                    KeyStates[e.key.keysym.scancode] = 0;
                }
                case SDL_JOYAXISMOTION:
                    controllers[e.jaxis.which].analog_sticks[e.jaxis.axis] = ((float)e.jaxis.value) / INT16_MAX;
                break;
            break;
        }
    }

    //SDL_Delay(9);

}

void V_SwapPresent(void)
{
#ifdef __USE_GL_RENDERER
    SDL_GL_SwapWindow(gv_Window);
#endif
}
