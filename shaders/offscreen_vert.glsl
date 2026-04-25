#version 450

layout(push_constant) uniform PushConstants2D {
    vec4 rectPx;   // x, y, width, height
    vec4 uv;       // u0, v0, u1, v1
    vec2 screenPx; // width, height
} pc;

layout(location = 0) out vec2 outUV;

void main() {
    // Define the 6 vertices of a unit quad (two triangles)
    const vec2 quadPos[6] = vec2[](
    vec2(0.0, 0.0),
    vec2(1.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 1.0)
    );

    // Use gl_VertexIndex to pick the vertex
    vec2 inPos = quadPos[gl_VertexIndex];

    // Convert to pixel-space position
    vec2 pixelPos_norm = pc.rectPx.xy + inPos * pc.rectPx.zw;
    ndc.x = pixelPos_norm.x * 2.0 - 1.0;
    ndc.y = 1.0 - pixelPos_norm.y * 2.0;  // flip

    gl_Position = vec4(ndc, 0.0, 1.0);

    // Interpolate UVs
    outUV = mix(pc.uv.xy, pc.uv.zw, inPos);
}


