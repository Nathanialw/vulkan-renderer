#version 450

layout(location = 0) in vec2 inUV;
layout(binding = 0) uniform sampler2D tex;

layout(push_constant) uniform PushConstants2D {
    vec4 rectPx;
    vec4 uv;
    vec2 screenPx;
    vec4 tintColor;
} pc;

layout(location = 0) out vec4 outColor;

void main() {
    vec4 sampled = texture(tex, inUV);
    outColor = vec4(sampled.b, sampled.g, sampled.r, sampled.a);
}