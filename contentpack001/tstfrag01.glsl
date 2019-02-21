#version 400

in float DEPTH;
in vec2 uvcoord;
out vec4 gl_FragColor;

uniform mat4 mvp;
uniform sampler2D tex;

void main() {
  gl_FragColor = texture(tex, uvcoord);
}
