#include "i_system.h"

#include <SDL2/SDL.h>

static char* bp;

void I_InitSystem(void)
{
    bp = SDL_GetBasePath();
}

void I_ShutdownSystem(void)
{
    SDL_free((void*)bp);
}

char* I_GetBasePath(void)
{
    return bp;
}

uint32_t I_MaxU32(uint32_t a, uint32_t b)
{
    if (a > b) return a;
    else return b;
}

uint32_t I_MinU32(uint32_t a, uint32_t b)
{
    if (a < b) return a;
    else return b;
}
