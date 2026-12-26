#version 330
in vec3 position;
uniform sampler2D texture0;
uniform vec3 eye;
out vec4 color;
void main() {
    vec3 n = normalize(position);
    vec2 uv = vec2(0.5 + atan(n.x,n.z)/6.2831853, 0.5 - asin(clamp(n.y,-1.,1.))/3.14159265);
    vec3 base = texture(texture0,uv).rgb;
    vec3 view = normalize(eye - position);
    float rim = 1.0 - max(0., dot(view,n));
    float light = max(0., dot(normalize(view + vec3(-0.4,0.65,0)),n));
    color = vec4(base*(0.56 + 0.59*light) + vec3(0.18,0.51,0.77)*pow(rim,4.0), 1);
}
