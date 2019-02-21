#include "i_system.h"
#include "w_wad.h"
#include <stdlib.h>
#include <string.h>

struct wadbuffer_s* mainWadBuffer;

void W_LoadWads(void)
{
    const char* primary_content_pack = "contentpack001.jwad";

    char p[1024];
    memset(p, 0, sizeof(p));
    memcpy(&p[0], I_GetBasePath(), strlen(I_GetBasePath()));
    memcpy(&p[strlen(I_GetBasePath())], primary_content_pack, strlen(primary_content_pack));

    Printf(p);
    mainWadBuffer = W_LoadWadBuffer(p);
    
    if (mainWadBuffer == NULL) Printf("Unable to load content buffer.");

}

void* W_RetrieveBytes(char* name, uint32_t* size)
{
    size_t i = 0;
    for (; i < mainWadBuffer->header.numLumps; i++) {
        if (strcmp(mainWadBuffer->sectorNames[i], name) == 0) {
            if (size != NULL) *size = mainWadBuffer->sectorSizes[i];
            return mainWadBuffer->sectorDataPointers[i];
        }
    }
    exit(-12);
}

void W_UnloadWads(void)
{

}
