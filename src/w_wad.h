#ifndef __W_WAD_H
#define __W_WAD_H

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#define WAD_FILENAME_LENGTH 16

typedef struct
{
    uint32_t offset;
    uint32_t size;
    char name[WAD_FILENAME_LENGTH];
} wad_directory_t;

typedef struct 
{
    char magic[4];
    uint32_t numLumps;
    uint32_t directoryOffset;
} wad_header_t;

/* misc wad stuff for io */
struct wadbuffer_s {
    wad_header_t header;

    uint32_t* sectorSizes;
    char** sectorNames;
    void** sectorDataPointers;

    void* fullmemloc;
};

struct wadbuffer_s* W_CreateEmptyWadBuffer(void);
void W_DeleteWadBuffer(struct wadbuffer_s*);
void W_WadBufferAddLump(struct wadbuffer_s* buffer, uint32_t lumpSize, char* lumpName, void* lumpData);
void W_WadBufferExportToFile(struct wadbuffer_s* buffer, const char* filename);
struct wadbuffer_s* W_LoadWadBuffer(const char* filename);

//
// w_reader.c
//
void W_LoadWads(void);
void* W_RetrieveBytes(char* name, uint32_t* size);
void W_UnloadWads(void);

#ifdef __cplusplus
}
#endif

#endif
