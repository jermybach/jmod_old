#ifndef __I_DEBUGGING_H
#define __I_DEBUGGING_H

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void Printf(char* fmt, ...);
void Error(int code, char* fmt, ...);

#ifdef __cplusplus
}
#endif

#endif// __I_DEBUGGING_H