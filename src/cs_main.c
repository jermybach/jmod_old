#include "cs_main.h"
#include "i_system.h"
#include "i_debugging.h"

void* g_pHostHandle;
uint32_t g_domainId;

#ifdef _WIN32
    static HMODULE coreClr;
#endif

const char* tpaFileNames = {
    "System.dll",

};

static char* buildTPAList() {

}

coreclr_initialize_ptr initializeCoreClr;
coreclr_create_delegate_ptr createManagedDelegate;
coreclr_shutdown_ptr shutdownCoreClr;

void CS_Init(void)
{
#ifdef _WIN32
    char coreclrpath[MAX_PATH];
    memset(coreclrpath, 0, MAX_PATH);

    memcpy(coreclrpath, I_GetBasePath(), strlen(I_GetBasePath()));
    memcpy(&coreclrpath[strlen(I_GetBasePath())], "coreclr.dll", strlen("coreclr.dll"));
    
    Printf("CoreCLR path: %s\n", coreclrpath);

    coreClr = LoadLibraryExA(coreclrpath, NULL, 0);

    initializeCoreClr = 
        (coreclr_initialize_ptr)        GetProcAddress(coreClr, "coreclr_initialize");

    createManagedDelegate = 
        (coreclr_create_delegate_ptr)   GetProcAddress(coreClr, "coreclr_create_delegate");
    
    shutdownCoreClr = 
        (coreclr_shutdown_ptr)          GetProcAddress(coreClr, "coreclr_shutdown");
    
    if (!initializeCoreClr || !shutdownCoreClr || !createManagedDelegate) {
        Printf("Couldn't load function pointers.");
    } else {
        Printf("Loaded function pointers.");
    }

#endif

    char apppath[MAX_PATH];
    memset(apppath, 0, MAX_PATH);

    memcpy(apppath, I_GetBasePath(), strlen(I_GetBasePath()));
    memcpy(&apppath[strlen(I_GetBasePath())], "jmbind.dll", strlen("jmbind.dll"));
    
    int hr = initializeCoreClr(
        apppath,
        "JmodScriptBindings",
        0,
        0,
        0,
        &g_pHostHandle,
        &g_domainId
    );

    if (!SUCCEEDED(hr) || g_pHostHandle == NULL) Printf("I dont think that worked.");
}

void CS_Shutdown(void)
{

#ifdef _WIN32
    
#endif
    //shutdownCoreClr(g_pHostHandle, g_domainId);

}
