#include "w_wad.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

const char jwad_magic[4] = { 'J', 'W', 'A', 'D' };

void W_WadBufferAddLump(struct wadbuffer_s* buffer, uint32_t lumpSize, char* lumpName, void* lumpData)
{
    uint32_t newLumpCount = buffer->header.numLumps + 1;
    uint32_t* newSizes;
    char** newNamePointers;
    void** newLumpPointers;


    newSizes = (uint32_t*)malloc(sizeof(uint32_t) * newLumpCount);
    newLumpPointers = (void**)malloc(sizeof(void**) * newLumpCount);
    newNamePointers = (char**)malloc(sizeof(char**) * newLumpCount);

    memcpy(newSizes, buffer->sectorSizes, sizeof(uint32_t) * buffer->header.numLumps);
    memcpy(newLumpPointers, buffer->sectorDataPointers, sizeof(void**) * buffer->header.numLumps);
    memcpy(newNamePointers, buffer->sectorNames, sizeof(char**) * buffer->header.numLumps);

    
    newSizes[newLumpCount - 1] = lumpSize;
    newLumpPointers[newLumpCount - 1] = lumpData;
    newNamePointers[newLumpCount - 1] = (char*)malloc(WAD_FILENAME_LENGTH);
    memset(newNamePointers[newLumpCount - 1], 0, WAD_FILENAME_LENGTH);
    memcpy(newNamePointers[newLumpCount - 1], lumpName, WAD_FILENAME_LENGTH);

    if (buffer->sectorDataPointers != NULL) free(buffer->sectorDataPointers);
    if (buffer->sectorSizes != NULL) free(buffer->sectorSizes);
    if (buffer->sectorNames != NULL) free(buffer->sectorNames);
    
    buffer->sectorDataPointers = newLumpPointers;
    buffer->sectorSizes = newSizes;
    buffer->sectorNames = newNamePointers;

    buffer->header.numLumps = newLumpCount;
}

struct wadbuffer_s* W_CreateEmptyWadBuffer(void)
{
    struct wadbuffer_s* buffer = (struct wadbuffer_s*)malloc(sizeof(struct wadbuffer_s));
    memset(buffer, 0, sizeof(struct wadbuffer_s));
    memcpy(buffer->header.magic, jwad_magic, 4);

    return buffer;
}

void W_DeleteWadBuffer(struct wadbuffer_s* buffer)
{
    if (buffer->sectorSizes != NULL) free((void*)buffer->sectorSizes);
    if (buffer->sectorDataPointers != NULL) free((void*)buffer->sectorDataPointers);
    if (buffer->sectorNames != NULL) free((void*)buffer->sectorNames);
    if (buffer->fullmemloc != NULL) free((void*)buffer->fullmemloc);
    
    free((void*)buffer);
}

void W_WadBufferExportToFile(struct wadbuffer_s* buffer, const char* filename)
{
    FILE* f = fopen(filename, "wb");
    buffer->header.directoryOffset = sizeof(wad_header_t);
    fwrite(&buffer->header, sizeof(wad_header_t), 1, f);

    // create directories, also computing offsets and what not
    wad_directory_t* dirtable = (wad_directory_t*)malloc(sizeof(wad_directory_t) * buffer->header.numLumps);
    for (size_t i = 0; i < buffer->header.numLumps; i++)
    {
        dirtable[i].size = buffer->sectorSizes[i];
        memcpy(dirtable[i].name, buffer->sectorNames[i], WAD_FILENAME_LENGTH);

        dirtable[i].offset = sizeof(wad_header_t) + (sizeof(wad_directory_t) * buffer->header.numLumps);
        for (int x = 0; x < i; x++) {
            dirtable[i].offset += dirtable[x].size;
        }
    }

    fwrite(dirtable, sizeof(wad_directory_t) * buffer->header.numLumps, 1, f);

    // write data
    for (size_t i = 0; i < buffer->header.numLumps; i++)
    {
        fwrite(buffer->sectorDataPointers[i], sizeof(char), buffer->sectorSizes[i], f);
    }

    fclose(f);
}

struct wadbuffer_s* W_LoadWadBuffer(const char* filename)
{
    FILE* input = fopen(filename, "rb");
    if (!input) return NULL;
    fseek(input, 0, SEEK_END);
    size_t inputLength = ftell(input);
    rewind(input);
    void* buffer = malloc(inputLength);
    fread(buffer, inputLength, 1, input);
    
    struct wadbuffer_s* wadbuffer = malloc(sizeof(struct wadbuffer_s));
    // unpack raw binary to wadbuffer intermediate
    memcpy(wadbuffer, buffer, sizeof(wad_header_t));

    wadbuffer->sectorSizes = (uint32_t*)malloc(sizeof(uint32_t) * wadbuffer->header.numLumps);
    wadbuffer->sectorNames = (char**)malloc(sizeof(char*) * wadbuffer->header.numLumps);
    wadbuffer->sectorDataPointers = (void**)malloc(sizeof(void*) * wadbuffer->header.numLumps);

    wadbuffer->fullmemloc = buffer;

    // unpack lump data.
    for (size_t i = 0; i < wadbuffer->header.numLumps; i++) {
        wad_directory_t* entry = (wad_directory_t*)((size_t)buffer + wadbuffer->header.directoryOffset + (i * sizeof(wad_directory_t)));

        wadbuffer->sectorNames[i] = malloc(sizeof(char) * WAD_FILENAME_LENGTH);
        memcpy(wadbuffer->sectorNames[i], entry->name, WAD_FILENAME_LENGTH);
        wadbuffer->sectorSizes[i] = entry->size;
        wadbuffer->sectorDataPointers[i] = (void*)((size_t)buffer + entry->offset);

    }
    return wadbuffer;
}