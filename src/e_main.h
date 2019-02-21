#ifndef __E_MAIN_H
#define __E_MAIN_H

#include "config.h"
#include <stdint.h>
#include "linmath.h"
#include "cgltf.h"

#pragma once
/* 
    This is my first ECS, and it is written in pure C. The latter the reason why so many things
    are very verbose and pointer heavy.
 */
/*
    A terribly long guide on adding pure C components

    step 1. define data struct

    typedef struct {
        ComponentID_t component_id;
        ...
    } Component_"YOUR Name"Data_t

    step 2. define component id in enum COMPONENT_ID
    step 3. define component id-size lookup in enum COMPONENT_ID_STRUCT_SIZES
            this is done similar to defining id, except with trailing _SIZE = sizeof(Component_"YOUR NAME"Data_t),
    step 4. Head over to e_main.c and add the ASCII text lookup for your id.
*/

#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>
typedef uint32_t ComponentID_t;

typedef struct {
    ComponentID_t component_id;
    vec3 position;
    vec3 rotation;
    vec3 scale;
} Component_WorldData_t;

typedef struct {
    ComponentID_t component_id;
    size_t meshdataSize;
    vec3* meshdata;
    size_t vertex_count;
    cgltf_primitive* primitive;
#ifdef __USE_GL_RENDERER
    uint32_t vbo_offset;
    uint32_t vbo_size;
    uint32_t ibo_offset;
    uint32_t ibo_size;
    mat4x4 modelmatrix;
#endif


} Component_ModelData_t;

Component_ModelData_t* EC_CreateModelData(void);
void EC_DeleteModelData(Component_ModelData_t*);

enum COMPONENT_ID {
    COMPONENT_WORLDDATA = 0,
    COMPONENT_MODELDATA,
    COMPONENT_COUNT,
};

enum COMPONENT_ID_STRUCT_SIZES {
    /*COMPONENT_WORLDDATA,*/ COMPONENT_WORLDDATA_SIZE = sizeof(Component_WorldData_t),
    /*COMPONENT_MODELDATA,*/ COMPONENT_MODELDATA_SIZE = sizeof(Component_ModelData_t),

};

extern const char* ComponentNameIndex[];

typedef struct {
    uint32_t componentCount;
    void** components;
} Entity_t;

#define ENTITY_PAGE_ENTITY_COUNT 64
typedef struct {
    uint32_t pageFlags;
    Entity_t* entities[ENTITY_PAGE_ENTITY_COUNT];
} EntityPage_t;

typedef EntityPage_t* EntityPageDirectory[1024];

void E_InitPageDirectory(void);
void E_ShutdownPageDirectory(void);

EntityPage_t* E_AddPage(uint32_t flags);
void E_DeletePage(uint32_t index);

Entity_t* E_AddEntity(int pageIndex);
void E_DeleteEntity(int pageIndex, int entity);

void E_AppendComponent(Entity_t*, void* component);
void* E_GetComponent(Entity_t*, int componentID);

extern EntityPageDirectory pageDirectory;

#ifdef __cplusplus
}
#endif

#endif//__E_MAIN_H