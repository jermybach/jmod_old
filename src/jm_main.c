#include "jm_main.h"
#include "i_system.h"
#include "i_debugging.h"

#include "v_window.h"
#include "r_main.h"
#include "e_main.h"
#include "w_wad.h"
#include "i_input.h"
#include "cs_main.h"

#include <stdlib.h>
void JM_MainLoop(void)
{
jm_mainloop_start:

    V_Think();
    R_Think();
    
    goto jm_mainloop_start;
}

void JM_Main(void) 
{
    I_InitSystem();
    W_LoadWads();

    Printf("I_InitInput()");
    I_InitInput();
    Printf("V_InitWindow()");
    V_InitWindow();

    Printf("E_InitPageDirectory()");
    E_InitPageDirectory();

    Printf("R_InitRenderer()");
    R_InitRenderer();

    Printf("CS_Init()");
    CS_Init();

    Printf("JM_MainLoop();");
    JM_MainLoop();
}

void JM_Quit(void)
{
    CS_Shutdown();
    R_ShutdownRenderer();
    E_ShutdownPageDirectory();
    V_ShutdownWindow();
    W_UnloadWads();
    I_ShutdownSystem();
    exit(0);
}