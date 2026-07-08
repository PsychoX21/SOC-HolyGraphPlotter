#version 430 core

layout(local_size_x = 16, local_size_y = 16) in;

struct Vertex {
    vec4 position; // 16-byte aligned
    vec4 normal;   // 16-byte aligned
};

layout(std430, binding = 0) buffer VertexBuffer {
    Vertex vertices[];
};

uniform float uTime;
uniform int uGridSize;
uniform float uXMin;
uniform float uXMax;
uniform float uYMin;
uniform float uYMax;
uniform float uHeightScale; // Scale multiplier for surface height

// Injected at compile time: C++ AST generates GLSL for each surface equation
float evaluate(float x, float y, float uTime) {
    return <HEIGHT_EXPR>;
}

float evaluate_dfdx(float x, float y, float uTime) {
    return <DFDX_EXPR>;
}

float evaluate_dfdy(float x, float y, float uTime) {
    return <DFDY_EXPR>;
}

void main() {
    uint i = gl_GlobalInvocationID.x;
    uint j = gl_GlobalInvocationID.y;
    
    // Grid size coordinates are [0, uGridSize] inclusive (total uGridSize + 1 points)
    if (i > uGridSize || j > uGridSize) return;
    
    float fx = float(i) / float(uGridSize);
    float fy = float(j) / float(uGridSize);
    
    float x = uXMin + fx * (uXMax - uXMin);
    float y = uYMin + fy * (uYMax - uYMin);
    
    float z = evaluate(x, y, uTime) * uHeightScale;
    float dfdx = evaluate_dfdx(x, y, uTime) * uHeightScale;
    float dfdy = evaluate_dfdy(x, y, uTime) * uHeightScale;
    
    vec3 n = normalize(vec3(-dfdx, -dfdy, 1.0));
    
    uint index = j * (uGridSize + 1) + i;
    
    // Write directly to GPU VRAM buffer
    vertices[index].position = vec4(x, y, z, 1.0);
    vertices[index].normal = vec4(n, 0.0);
}
