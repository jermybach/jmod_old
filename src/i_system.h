#ifndef __I_SYSTEM_H
#define __I_SYSTEM_H

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

void I_InitSystem(void);
void I_ShutdownSystem(void);

char* I_GetBasePath(void);

uint32_t I_MaxU32(uint32_t, uint32_t);
uint32_t I_MinU32(uint32_t, uint32_t);

#ifdef __cplusplus
}
#endif

#endif
