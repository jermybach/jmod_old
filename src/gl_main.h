#ifndef __GL_MAIN_H
#define __GL_MAIN_H

#include <GL/glew.h>
#include "linmath.h"

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void GL_Init(void);
void GL_Shutdown(void);
void GL_BeginFrame(void);
void GL_UpdateCamera(vec3 eye);

#ifdef __cplusplus
}
#endif


#endif//__GL_MAIN_H