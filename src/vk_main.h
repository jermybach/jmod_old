#ifndef __VK_MAIN_H
#define __VK_MAIN_H

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __USE_VK_RENDERER

void VK_Init(void);
void VK_Shutdown(void);
void VK_BeginFrame(void);

#endif

#ifdef __cplusplus
}
#endif


#endif//__GL_MAIN_H