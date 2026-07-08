#version 430 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;

out vec3 FragPos;
out vec3 Normal;
out float Height;

uniform mat4 uMVP;
uniform mat4 uModel;
uniform mat3 uNormalMatrix;

void main() {
    gl_Position = uMVP * vec4(vPosition, 1.0);
    FragPos = vec3(uModel * vec4(vPosition, 1.0));
    Normal = normalize(uNormalMatrix * vNormal);
    Height = vPosition.z; // In our mesh generation, Z is the height coordinate
}
