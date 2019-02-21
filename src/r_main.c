#include "r_main.h"
#include "config.h"
#include "gl_main.h"
#include "vk_main.h"
#include "dx11_main.h"
#include "v_window.h"
#include "i_input.h"

static vec3 eye;

vec3 playerPosition;
float playerRotationY; // affects left right
float playerRotationX; // affects up down

#define CONTROLLER_INPUT_TERMIANTION .1666f

void R_InitRenderer(void)
{
    eye[0] = 6.f;
    eye[1] = 2.f;
    eye[2] = 2.f;

    playerPosition[0] = 1;
    playerPosition[1] = 0;
    playerPosition[2] = 1;
    playerRotationX = 0;
    playerRotationY = 0;

#ifdef __USE_GL_RENDERER
    GL_Init();
#elif defined(__USE_VK_RENDERER)
    VK_Init();
#elif defined(__USE_DX_RENDERER)
    DX11_Init();
#endif
}

void R_ShutdownRenderer(void)
{
#if defined(__USE_GL_RENDERER)
    GL_Shutdown();
#elif defined(__USE_VK_RENDERER)
    VK_Shutdown();
#elif defined(__USE_DX_RENDERER)
    DX11_Shutdown();
#endif

}

void R_Think(void)
{
    float speed = (controllers[0].analog_sticks[0] + controllers[0].analog_sticks[1]) / 2;

    if (controllers[0].analog_sticks[3] >= CONTROLLER_INPUT_TERMIANTION || controllers[0].analog_sticks[3] <= -CONTROLLER_INPUT_TERMIANTION) {
        playerRotationY += controllers[0].analog_sticks[3] * deltaTime * 0.005;
    }

    float translation_x = 0;//controllers[0].analog_sticks[1] * sin(playerRotationY);
    float translation_z = 0;//controllers[0].analog_sticks[1] * cos(playerRotationY);

    if (controllers[0].analog_sticks[1] >= CONTROLLER_INPUT_TERMIANTION || controllers[0].analog_sticks[1] <= -CONTROLLER_INPUT_TERMIANTION) {
        translation_x = controllers[0].analog_sticks[1] * cos(playerRotationY - M_HALF_PI);
        translation_z = controllers[0].analog_sticks[1] * sin(playerRotationY - M_HALF_PI);
    }

    if (controllers[0].analog_sticks[0] >= CONTROLLER_INPUT_TERMIANTION || controllers[0].analog_sticks[0] <= -CONTROLLER_INPUT_TERMIANTION) {
        translation_x -= controllers[0].analog_sticks[0] * cos(playerRotationY);
        translation_z -= controllers[0].analog_sticks[0] * sin(playerRotationY);
    }

    playerPosition[0] += translation_x  * deltaTime * 0.01;
    playerPosition[2] += translation_z  * deltaTime * 0.01;

    mat4x4 view;

    //mat4x4_look_at(view, eye, center, up);
    mat4x4_identity(view);
    mat4x4 betterview;
    mat4x4_rotate(betterview, view, 0.0, 1.0, 0.0, playerRotationY);
    mat4x4_translate_in_place(betterview, playerPosition[0], -2.f, playerPosition[2]);

#ifdef __USE_GL_RENDERER
    GL_UpdateCamera(betterview);
    GL_BeginFrame();
    V_SwapPresent();
#elif defined(__USE_VK_RENDERER)
    VK_BeginFrame();    
#elif defined(__USE_DX_RENDERER)
    DX11_BeginFrame();
#endif
}