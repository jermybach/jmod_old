#version 400

in vec3 vp;
in vec2 texcoord;

out float DEPTH;
out vec2 uvcoord;

uniform mat4 mvp;

#define CAMERA_ZFAR 100.0f

void main() {
  gl_Position = mvp * vec4(vp, 1.0);
  DEPTH = gl_Position.z / CAMERA_ZFAR;
  uvcoord = texcoord;
}
