#version 330
in vec2 uv;
in float shade;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
out vec4 color;
void main() {
    vec3 base = texture(texture0,uv).rgb * colDiffuse.rgb;
    vec3 led = vec3(0.1,1.0,0.65)*max(0.,base.g - base.r)*1.3;
    color = vec4(base * shade * vec3(1.,1.15,1.35) + led,1);
}
