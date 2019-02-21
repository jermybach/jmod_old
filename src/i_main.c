#include "jm_main.h"
#include "i_args.h"


int main(int argc, char* argv[]) 
{
    i_argc = argc;
    i_argv = argv;

    JM_Main();

    return 0;
}