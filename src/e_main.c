#include "e_main.h"

#include <string.h>
#include <stdlib.h>

const char* ComponentNameIndex[] = {
    "World Data",
    "Model Data"
};

EntityPageDirectory pageDirectory;
static int pageCount;

Component_ModelData_t* EC_CreateModelData(void)
{
    Component_ModelData_t* md = (Component_ModelData_t*)malloc(sizeof(Component_ModelData_t));
    md->component_id = COMPONENT_MODELDATA;
    md->meshdata = NULL;

#ifdef __USE_GL_RENDERER
#endif
    return md;
}

void EC_DeleteModelData(Component_ModelData_t* md)
{
    free(md);
}

Component_WorldData_t* EC_CreateWorldData(void)
{
    Component_WorldData_t* wd = (Component_WorldData_t*)malloc(sizeof(Component_WorldData_t));
    memset(wd, 0, sizeof(Component_WorldData_t));
    wd->component_id = COMPONENT_WORLDDATA;

    return wd;
}

Entity_t* E_AddEntity(int pageIndex)
{
    Entity_t* ent = (Entity_t*)malloc(sizeof(Entity_t));
    memset(ent, 0, sizeof(ent));


    size_t i = 0;
    for (; i < ENTITY_PAGE_ENTITY_COUNT; i++) {
        if (pageDirectory[pageIndex]->entities[i] == 0) goto E_AddEntity_Set;
    }
E_AddEntity_Set:
    
    pageDirectory[pageIndex]->entities[i] = ent;
    
    return ent;
}

void E_DeleteEntity(int pageIndex, int entity)
{

}

void E_AppendComponent(Entity_t* entity, void* component)
{
    if (entity->componentCount == 0) {
        entity->componentCount = 1;
        entity->components = malloc(sizeof(void*));
        entity->components[0] = component;
    } else {
        int newCount = entity->componentCount + 1;
        void** newComponentIndex = malloc(sizeof(void*) * newCount);
        
        if (newCount > 0)
            memcpy(newComponentIndex, entity->components, sizeof(void*) * entity->componentCount);
        newComponentIndex[entity->componentCount] = component;
        
        if (entity->components != 0) free(entity->components);
        entity->components = newComponentIndex;
        entity->componentCount = newCount;
    }
}

void* E_GetComponent(Entity_t* ent, int componentID)
{
    for (int i = 0; i < ent->componentCount; i++) {
        ComponentID_t* idptr;
        // ID pointer is always first 32 bits of component struct
        idptr = ent->components[i];
        if (*idptr == componentID) return ent->components[i];
    }
    return NULL;
}

void E_InitPageDirectory(void)
{
    memset(pageDirectory, 0, sizeof(pageDirectory));
    pageCount = 0;
    // create test page directory, test object
    
}

void E_ShutdownPageDirectory(void)
{
    
}
static void recalculateUsedPages() {
    pageCount = 0;
    for (size_t i = 0; i < COUNT_OF(pageDirectory); i++) {
        if (pageDirectory[i] != 0)
            pageCount++;
    }
}

EntityPage_t* E_AddPage(uint32_t flags)
{
    // Use first free page
    size_t i = 0;
    for (; i < COUNT_OF(pageDirectory); i++) {
        if (pageDirectory[i] == 0) break;
    }

    pageDirectory[i] = (EntityPage_t*)malloc(sizeof(EntityPage_t));
    pageDirectory[i]->pageFlags = flags;
    memset(pageDirectory[i]->entities, 0, sizeof(pageDirectory[i]->entities));

    return pageDirectory[i];
}

void E_DeletePage(uint32_t index)
{

}
