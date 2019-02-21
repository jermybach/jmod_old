#include "i_debugging.h"
#include <stdarg.h>
#include <stdio.h>

void Printf(char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    putchar('\n');
}

void Error(int code, char* fmt, ...)
{
    printf("Error[%#010x]: ", code);
    
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    putchar('\n');
}
