#ifndef __R_MAIN_H
#define __R_MAIN_H

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void R_InitRenderer(void);
void R_ShutdownRenderer(void);
void R_Think(void);

#ifdef __cplusplus
}
#endif

#endif//__R_MAIN_H