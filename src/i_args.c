#include "i_args.h"

int i_argc;
char** i_argv;

size_t I_CheckArg(const char* arg)
{
	size_t i;
	
	for(i = 0; i < i_argc; i++)
	{
		if (strcmp(arg, i_argv[i]) == 0) return i;
	}
	return 0;
}

char* I_CheckArgParam(const char* arg) {
	size_t index = I_CheckArg(arg);

	if (index <= 0) return NULL;
	if (index + 1 <= i_argc) return i_argv[index + 1];

	return NULL;
}
