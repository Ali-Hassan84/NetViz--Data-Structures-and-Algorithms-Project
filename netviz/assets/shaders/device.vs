#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
uniform mat4 mvp;
out vec2 uv;
out float shade;
void main() {
    uv = vertexTexCoord;
    shade = 0.54 + 0.64 * max(0.,dot(vertexNormal,normalize(vec3(-0.3,1.,0.65))));
    gl_Position = mvp * vec4(vertexPosition,1);
}
