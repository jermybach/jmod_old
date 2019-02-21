#ifndef __I_ARGS_H
#define __I_ARGS_H

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

extern int i_argc;
extern char** i_argv;

size_t I_CheckArg(const char* arg);
char* I_CheckArgParam(const char* arg);


#ifdef __cplusplus
}
#endif

#endif//__JM_MAIN_H