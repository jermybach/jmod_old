#include "gl_main.h"
#include "i_debugging.h"
#include "linmath.h"

#include "e_main.h"
#include "w_wad.h"
#include "obj_loader.h"
#include "v_window.h"
#include <GL/glew.h>
#include <cgltf.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#ifdef __USE_GL_RENDERER
// TODO: Find a better model loader

#define CAMERA_ZFAR 100.f

static EntityPage_t* graphicsEntityPage;

vec3 camera_location = { 2, 2, 2 };

struct vertex_data_structure {
    float pos_x, pos_y, pos_z;
    float U, V;
    // probably put normals in here
};

struct vertex_data_structure* gl_input_vertex_data = NULL;
unsigned int gl_input_vertex_data_count = 0;

GLuint shader_program;
GLint uniform_mvp;
mat4x4 vp; // needs to be updated on camera change

GLuint *ibo_data = NULL;
GLuint ibo_count = 0;

GLfloat *vertex_data = NULL;
GLuint vertex_data_size = 0;
uint32_t vertex_count = 0;

GLuint vao, vbo, ibo;
GLuint error_texture;

void GLAPIENTRY
MessageCallback( GLenum source,
                 GLenum type,
                 GLuint id,
                 GLenum severity,
                 GLsizei length,
                 const GLchar* message,
                 const void* userParam )
{
  Printf( "GL CALLBACK: %s type = 0x%x, severity = 0x%x, message = %s\n",
           ( type == GL_DEBUG_TYPE_ERROR ? "** GL ERROR **" : "" ),
            type, severity, message );
}

static GLint GL_CompileShader(char* filename, GLenum shaderType) {
    GLchar* srccode = (GLchar*)W_RetrieveBytes(filename, NULL);

    GLuint shader = glCreateShader(shaderType);
    glShaderSource(shader, 1, &srccode, NULL);
    glCompileShader(shader);
    GLint result;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &result);
    if (result == GL_FALSE) {
        GLint infoLogLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLogLength);
        char* buffer = (char*)malloc(infoLogLength + 1);
        glGetShaderInfoLog(shader, infoLogLength, NULL, buffer);
        Printf("Shader Compilation Error(%s): %s\n", filename, buffer);
        free(buffer);
        return 0;
    }

    return shader;
}

GLint GL_CreateProgram(char* vertShaderFile, char* fragShaderFile)
{
    GLint vs = GL_CompileShader(vertShaderFile, GL_VERTEX_SHADER);
    GLint fs = GL_CompileShader(fragShaderFile, GL_FRAGMENT_SHADER);

    GLint program = glCreateProgram();
    glAttachShader(program, fs);
    glAttachShader(program, vs);
    glLinkProgram(program);
    GLint result;
    glGetProgramiv(program, GL_LINK_STATUS, &result);
    if (result == GL_FALSE) {
        return 0;
    }
    return program;
}

static int entityCount = 0;
void E_GL_CreateObject(const char* filename)
{
    Entity_t* test_model = E_AddEntity(0);

    E_AppendComponent(test_model, EC_CreateModelData());
    //E_AppendComponent(test_model, EC_CreateWorldData());
    
    Component_ModelData_t* md = (Component_ModelData_t*)E_GetComponent(test_model, COMPONENT_MODELDATA);

    uint32_t sz;
    void* raw_bytes = (void*)W_RetrieveBytes(filename, &sz);

    if (raw_bytes == NULL) Printf("Unable to load %s", filename);
    
    cgltf_options options = {0};
    cgltf_data* data = NULL;

    cgltf_result result = cgltf_parse(&options, raw_bytes, sz, &data);
    
    if (result != cgltf_result_success) exit(-22);

    cgltf_load_buffers(&options, data, NULL);

    mat4x4_identity(md->modelmatrix);
    mat4x4_translate(md->modelmatrix, 0.0f, 0.0f, 0.0f);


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
            else md->primitive = primitive;
            Printf("Got triangle primitve");

            // recalculate ibo

            if (primitive->indices->component_type = cgltf_component_type_r_16u) {
                uint32_t* newibobuffer = malloc((sizeof(uint32_t) * ibo_count) + (sizeof(uint32_t) * primitive->indices->count));
                if (ibo_data != NULL) {
                    memcpy(newibobuffer, ibo_data, ibo_count * sizeof(uint32_t));
                    free(ibo_data);
                }
                ibo_data = newibobuffer;

                uint16_t* thedata = 
                    (uint16_t*)(
                        (size_t)primitive->indices->buffer_view->buffer->data + primitive->indices->buffer_view->offset
                        );

                md->ibo_offset = ibo_count;
                for (size_t iii = 0; iii < primitive->indices->count; iii++) {
                    uint16_t value = thedata[iii] + (vertex_count);
                    ibo_data[iii + md->ibo_offset] = value;
                    ibo_count++;
                }
            }
            else if (primitive->indices->component_type = cgltf_component_type_r_32u) {
                uint32_t* newibobuffer = malloc((sizeof(uint32_t) * ibo_count) + (sizeof(uint32_t) * primitive->indices->count));
                if (ibo_data != NULL) {
                    memcpy(newibobuffer, ibo_data, ibo_count * sizeof(uint32_t));
                    free(ibo_data);
                }
                ibo_data = newibobuffer;

                uint32_t* thedata = 
                    (uint32_t*)(
                        (size_t)primitive->indices->buffer_view->buffer->data + primitive->indices->buffer_view->offset
                        );
                md->ibo_offset = ibo_count;
                for (size_t iii = 0; iii < primitive->indices->count; iii++) {
                    ibo_data[iii + md->ibo_offset] = thedata[iii] + (vertex_count);
                    ibo_count++;
                }
            }
            else {
            }

            int vertex_indice = 0, uv_indice = 0;
            for (int attrib = 0; attrib < primitive->attributes_count; attrib++) {
                switch(primitive->attributes[attrib].type) {
                    case cgltf_attribute_type_position:
                        vertex_indice = attrib;
                        break;
                        case cgltf_attribute_type_texcoord:
                        uv_indice = attrib;
                        break;
                }
            }

            int total_vertex_loop = primitive->attributes[0].data->count;
            
            if (gl_input_vertex_data_count = 0) {
                gl_input_vertex_data = malloc(sizeof(struct vertex_data_structure) * total_vertex_loop);
            } else {
                struct vertex_data_structure* tmpvibuffer = malloc(sizeof(struct vertex_data_structure) * (total_vertex_loop + gl_input_vertex_data_count));
                memcpy(tmpvibuffer, gl_input_vertex_data, sizeof(struct vertex_data_structure) * gl_input_vertex_data_count);
                free(gl_input_vertex_data);
                gl_input_vertex_data = tmpvibuffer;
            }
            
            float* __vertexDataBuffer =
                (float*)((size_t)primitive->attributes[vertex_indice].data->buffer_view->buffer->data + primitive->attributes[vertex_indice].data->buffer_view->offset);
            float* __uvDataBuffer =
                (float*)((size_t)primitive->attributes[uv_indice].data->buffer_view->buffer->data + primitive->attributes[uv_indice].data->buffer_view->offset);
            

            for (int i = gl_input_vertex_data_count; i < gl_input_vertex_data_count + total_vertex_loop; i++) {
                gl_input_vertex_data[i].pos_x = __vertexDataBuffer[i*3];
                gl_input_vertex_data[i].pos_y = __vertexDataBuffer[i*3 + 1];
                gl_input_vertex_data[i].pos_z = __vertexDataBuffer[i*3 + 2];
                gl_input_vertex_data[i].U = __uvDataBuffer[i*2];
                gl_input_vertex_data[i].V = __uvDataBuffer[i*2 + 1];
            }
            
            gl_input_vertex_data_count += total_vertex_loop;

            Printf("Total vertex looping: %d\nTotal uv looping: %d", total_vertex_loop, primitive->attributes[uv_indice].data->count);
            Printf("Total vertex: %d\nTotal uv: %d", 
            primitive->attributes[0].data->buffer_view->size, 
            primitive->attributes[uv_indice].data->buffer_view->size);



            for (int attrib = 0; attrib < primitive->attributes_count; attrib++) {
                
                if (primitive->attributes[attrib].type == cgltf_attribute_type_position) {
                    Printf("Found position data (size:%d, ptr:%#10x", 
                        primitive->attributes[attrib].data->buffer_view->buffer->size, 
                        primitive->attributes[attrib].data->buffer_view->buffer->data
                    );

                    GLfloat* tmpvertexdatabuffer = (GLfloat*)malloc(vertex_data_size + primitive->attributes[attrib].data->buffer_view->buffer->size);
                    if (vertex_data != NULL) {
                        memcpy(tmpvertexdatabuffer, vertex_data, vertex_data_size);
                        free(vertex_data);
                    }

                    memcpy(
                        (void*)((size_t)tmpvertexdatabuffer + vertex_data_size), 
                        primitive->attributes[attrib].data->buffer_view->buffer->data, 
                        primitive->attributes[attrib].data->buffer_view->buffer->size
                        );
                    
                    vertex_data_size += primitive->attributes[attrib].data->buffer_view->size;
                    vertex_data = tmpvertexdatabuffer;
                    vertex_count += primitive->attributes[attrib].data->count;
                    md->vertex_count = primitive->attributes[attrib].data->count;
                } else if (primitive->attributes[attrib].type == cgltf_attribute_type_normal) {
                    Printf("Found normal data");
                } else if (primitive->attributes[attrib].type == cgltf_attribute_type_texcoord) {
                    Printf("Found Texcoord data");
                    Printf("AttrbiType: %d", primitive->attributes[attrib].data->component_type);
                    Printf("UV Count: %d", primitive->attributes[attrib].data->count);
/*
                    GLfloat* tmpUVbuffer = (GLfloat*)malloc(uv_count * 2 * sizeof(GLfloat) + primitive->attributes[attrib].data->buffer_view->size);
                    if (vertex_data != NULL) {
                        memcpy(tmpUVbuffer, uv_data, uv_count * 2 * sizeof(float));
                        free(vertex_data);
                    }

                    memcpy(
                        (void*)((size_t)tmpvertexdatabuffer + vertex_data_size), 
                        primitive->attributes[attrib].data->buffer_view->buffer->data, 
                        primitive->attributes[attrib].data->buffer_view->buffer->size
                        );
                    
                    vertex_data_size += primitive->attributes[attrib].data->buffer_view->size;
                    vertex_data = tmpvertexdatabuffer;
                    vertex_count += primitive->attributes[attrib].data->count;
                    md->vertex_count = primitive->attributes[attrib].data->count;
*/
                }
            }
        }
    }
end_of_obj_loader:
    Printf("Done with object loading.");
}

void GL_UpdateCamera(mat4x4 view)
{
    mat4x4 refident, tmp_mvp;
    mat4x4 model, projection;

    
    mat4x4_translate(model, 0.0, 0.0, 0.0);

    mat4x4_perspective(projection, degreesToRadians(60.0f), (float)gV_WindowWidth / gV_WindowHeight, 1.0f, CAMERA_ZFAR);
    
    mat4x4_mul(vp, projection, view);
}

GLuint GL_CreateTextureResource(char* src)
{
    int imgwidth, imgheight, imgbpp;
    int buffer_length;
    unsigned char* buffer = (unsigned char*)W_RetrieveBytes(src, &buffer_length);
    unsigned char* rgb = stbi_load_from_memory(buffer, buffer_length, &imgwidth, &imgheight, &imgbpp, 3);
    Printf("bl: %d", buffer_length);

    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    
    if (rgb == NULL) exit(-222);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, imgwidth, imgheight, 0, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(rgb);
    return texID;
}

void GL_Init(void)
{
    vec3 eye = { -1, 2, -2 };
    GL_UpdateCamera(eye);

    glewExperimental = GL_TRUE;
    glewInit();
    GLint result;

    Printf("GLEW Version: %s", glewGetString(GLEW_VERSION));
    Printf("Renderer: %s\nOpenGL Version: %s", glGetString(GL_RENDERER), glGetString(GL_VERSION));

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_CULL_FACE);
    glDepthFunc(GL_LESS);
    
    glFrontFace(GL_CCW);
    glCullFace(GL_BACK);

    graphicsEntityPage = E_AddPage(0);
    
    error_texture = GL_CreateTextureResource("tstrm002.png");

    E_GL_CreateObject("tstrm002.gltf");
    //E_GL_CreateObject("tstplane.gltf");

    Printf("Count: v: %d i: %d", gl_input_vertex_data_count, ibo_count);
    
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData( GL_ARRAY_BUFFER,
        gl_input_vertex_data_count * sizeof(struct vertex_data_structure),
        gl_input_vertex_data,
        GL_STATIC_DRAW ); 

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(struct vertex_data_structure), 0); // define layout
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(struct vertex_data_structure), sizeof(float)*3); // define layout
    glEnableVertexAttribArray(1);

    shader_program = GL_CreateProgram("tstvert01.glsl", "tstfrag01.glsl");

    /*
    
    */

    glGenBuffers(1, &ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 
    ibo_count * sizeof(uint32_t),
    (void*)ibo_data,
        GL_STATIC_DRAW);

    uniform_mvp = glGetUniformLocation(shader_program, "mvp");
    if (uniform_mvp == -1) Printf("Unable to bind uniform mvp");
}

void GL_Shutdown(void)
{
        
}

void GL_BeginFrame(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Pass #1 (?) draw static terrain located in first pageframe
    glUseProgram(shader_program);
    
    for (size_t ent = 0; ent < ENTITY_PAGE_ENTITY_COUNT; ent++) {
        Component_ModelData_t* md = (Component_ModelData_t*)E_GetComponent(graphicsEntityPage->entities[0], COMPONENT_MODELDATA);
 
        if (md != NULL) {
            mat4x4 mvp;
            mat4x4_mul(mvp, vp, md->modelmatrix);
            glUniformMatrix4fv(uniform_mvp, 1, GL_FALSE, mvp);
            glBindTexture(GL_TEXTURE_2D, error_texture);
            glBindVertexArray(vao);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

            glDrawElements(GL_TRIANGLES, md->vertex_count * 9, GL_UNSIGNED_INT, (void*)(md->ibo_offset));
            // TODO: WHen indicies are obtained, use glDrawElements
        }
    }
}
#endif