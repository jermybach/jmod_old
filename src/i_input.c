#include "i_input.h"
#include <string.h>

uint8_t KeyStates[SDL_NUM_SCANCODES];
struct ControllerState_s controllers[4];


void I_InitInput(void)
{
    memset(KeyStates,0,sizeof(uint8_t)*SDL_NUM_SCANCODES);
    memset(controllers,0,sizeof(struct ControllerState_s)*4);

}

void I_ShutdownInput(void)
{

}