#version 430 core

in vec3 FragPos;
in vec3 Normal;

out vec4 fColor;

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

uniform Light uLight;
uniform Material uMaterial;
uniform vec3 uViewPos;

void main() {
    // 1. Ambient
    vec3 ambient = uLight.ambient * uMaterial.ambient;
    
    // 2. Diffuse
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(uLight.position - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = uLight.diffuse * (diff * uMaterial.diffuse);
    
    // 3. Specular (Phong model)
    vec3 viewDir = normalize(uViewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), uMaterial.shininess);
    vec3 specular = uLight.specular * (spec * uMaterial.specular);
    
    // Final color
    vec3 resultColor = ambient + diffuse + specular;
    fColor = vec4(resultColor, 1.0);
}
