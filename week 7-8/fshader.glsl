#version 430 core

in vec3 FragPos;
in vec3 Normal;
in float Height;

out vec4 fColor;

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

uniform Light uLight;
uniform vec3 uViewPos;

void main() {
    // 1. Height-to-color mapping (Cyan-Blue to Purple to Gold-Orange gradient)
    // We dynamically adjust range based on height, but assuming [-1.0, 1.0] as base
    float t = (Height + 1.0) * 0.5; // Map from [-1.0, 1.0] to [0.0, 1.0]
    t = clamp(t, 0.0, 1.0);
    
    vec3 lowColor  = vec3(0.0, 0.5, 1.0);  // Cyan-Blue
    vec3 midColor  = vec3(0.5, 0.0, 0.9);  // Royal Purple
    vec3 highColor = vec3(1.0, 0.6, 0.0);  // Gold-Orange
    
    vec3 materialDiffuse;
    if (t < 0.5) {
        materialDiffuse = mix(lowColor, midColor, t * 2.0);
    } else {
        materialDiffuse = mix(midColor, highColor, (t - 0.5) * 2.0);
    }
    
    vec3 materialAmbient = materialDiffuse * 0.3; // Ambient matches diffuse but darker
    vec3 materialSpecular = vec3(0.8, 0.8, 0.8);  // White specular highlights
    float shininess = 16.0;

    // 2. Ambient lighting
    vec3 ambient = uLight.ambient * materialAmbient;
    
    // 3. Diffuse lighting
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(uLight.position - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = uLight.diffuse * (diff * materialDiffuse);
    
    // 4. Specular lighting (Phong model)
    vec3 viewDir = normalize(uViewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    vec3 specular = uLight.specular * (spec * materialSpecular);
    
    // Combine
    vec3 resultColor = ambient + diffuse + specular;
    fColor = vec4(resultColor, 1.0);
}
