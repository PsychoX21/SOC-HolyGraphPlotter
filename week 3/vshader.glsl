#version 430 core

layout(location = 0) in vec4 vPosition;
layout(location = 1) in vec4 vColor;

out vec4 color;

// Uniform MVP matrix
uniform mat4 uMVP;

void main() {
    gl_Position = uMVP * vPosition;
    color = vColor;
}
