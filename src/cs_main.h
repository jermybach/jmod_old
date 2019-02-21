#ifndef __CS_MAIN_H
#define __CS_MAIN_H

#pragma once

#include <stdint.h>
#include <coreclrhost.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#endif

void CS_Init(void);
void CS_Shutdown(void);


#endif//__CS_MAIN_H