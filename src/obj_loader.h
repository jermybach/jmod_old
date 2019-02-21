#ifndef __OBJ_LOADER_H
#define __OBJ_LOADER_H

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include "linmath.h"

struct object_s {
    size_t vertexCount;
    vec3* vertexData;

    size_t indiceCount;
    vec2* indiceData;

};

struct object_s OBJ_LoadModel(char* filename);
void OBJ_DeleteModel(struct object_s);
#ifdef __cplusplus
}
#endif

#endif//__OBJ_LOADER_H