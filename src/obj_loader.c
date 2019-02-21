#include "obj_loader.h"
#include "w_wad.h"

#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

#include "b64.h"

struct object_s OBJ_LoadModel(char* filename)
{
    struct object_s buffer;
    memset(&buffer,0,sizeof(struct object_s));

    uint32_t sz;
    void* raw_bytes = W_RetrieveBytes(filename, &sz);

    if (raw_bytes == NULL) Printf("Unable to load %s", filename);
    
    cgltf_options options = {0};
    cgltf_data* data = NULL;

    cgltf_result result = cgltf_parse(&options, raw_bytes, sz, &data);
    
    if (result != cgltf_result_success) exit(-22);
    for (int b = 0; b < data->buffers_count; b++) {
        Printf(data->buffers[b].uri);
    }

    cgltf_load_buffers(&options, data, NULL);

    for (int n = 0; n < data->nodes_count; n++) {
        Printf("Examining %s", data->nodes[n].name);
        if (data->nodes[n].mesh != NULL) {
            cgltf_mesh* mesh = data->nodes[n].mesh;
            cgltf_primitive* primitive = NULL;

            // we are only interested in triangle primitives
            for (int prim = 0; prim < mesh->primitives_count; prim++) {
                if (mesh->primitives[prim].type != cgltf_primitive_type_triangles) continue;
                else { primitive = &mesh->primitives[prim]; }
            }
            if (primitive == NULL) goto end_of_obj_loader;

            Printf("Got triangle primitve");
            for (int attrib = 0; attrib < primitive->attributes_count; attrib++) {
                if (primitive->attributes[attrib].type == cgltf_attribute_type_position) {
                    Printf("Found position data");

                    Printf("ptrfloat: %f\n", ((float*)primitive->attributes[attrib].data->buffer_view->buffer->data)[3*32]);
                    buffer.vertexData = primitive->attributes[attrib].data->buffer_view->buffer->data;
                    buffer.vertexCount = primitive->attributes[attrib].data->count;
                    
                } else if (primitive->attributes[attrib].type == cgltf_attribute_type_normal) {
                    Printf("Found normal data");
                }
            }
        }
    }
/*
    for (int i = 0; i < data->meshes_count; i++) {
        Printf("Examining %s", data->meshes[i].name);
        for (int p = 0; p < data->meshes[i].primitives_count; p++) {
            for (int a = 0; a < data->meshes[i].primitives[p].attributes_count; a++) {
                if (data->meshes[i].primitives[p].attributes[a].name == "POSITION") {
                    buffer.vertexData = data->meshes[i].primitives[p].attributes[a].data->buffer_view->buffer->data;
                    buffer.vertexCount = data->meshes[i].primitives[p].attributes[a].data->count;
                    buffer.indiceData = data->meshes[i].primitives[p].indices->buffer_view->buffer->data;
                    buffer.indiceCount = data->meshes[i].primitives[p].indices->count;
                }
            }
        }
    }
    */
end_of_obj_loader:

    return buffer;
}

void OBJ_DeleteModel(struct object_s object)
{

}
