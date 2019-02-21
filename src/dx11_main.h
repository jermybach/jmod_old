#ifndef __DX11_MAIN_H
#define __DX11_MAIN_H

#include "config.h"

#ifdef __USE_DX_RENDERER

void DX11_Init(void);

void DX11_Shutdown(void);

void DX11_BeginFrame(void);

#endif//__USE_DX_RENDERER

#endif//__DX11_MAIN_H