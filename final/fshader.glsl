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
uniform int uShadingMode; // 0 = Phong Shading, 1 = Flat/Unlit Shading
uniform int uColormapMode; // 0 = Jet, 1 = Viridis, 2 = Inferno, 3 = CoolWarm, 4 = Ocean, 5 = Slope, 6 = Contour
uniform float uAlpha; // Transparent blending control

// Jet (Heatmap) colormap
vec3 getJet(float t) {
    if (t < 0.25) return mix(vec3(0.0, 0.0, 0.5), vec3(0.0, 0.5, 1.0), t * 4.0);
    else if (t < 0.5) return mix(vec3(0.0, 0.5, 1.0), vec3(0.5, 1.0, 0.5), (t - 0.25) * 4.0);
    else if (t < 0.75) return mix(vec3(0.5, 1.0, 0.5), vec3(1.0, 0.5, 0.0), (t - 0.5) * 4.0);
    else return mix(vec3(1.0, 0.5, 0.0), vec3(0.8, 0.0, 0.0), (t - 0.75) * 4.0);
}

// Viridis colormap
vec3 getViridis(float t) {
    if (t < 0.25) return mix(vec3(0.267, 0.004, 0.329), vec3(0.231, 0.322, 0.545), t * 4.0);
    else if (t < 0.5) return mix(vec3(0.231, 0.322, 0.545), vec3(0.129, 0.569, 0.553), (t - 0.25) * 4.0);
    else if (t < 0.75) return mix(vec3(0.129, 0.569, 0.553), vec3(0.369, 0.788, 0.384), (t - 0.5) * 4.0);
    else return mix(vec3(0.369, 0.788, 0.384), vec3(0.992, 0.906, 0.141), (t - 0.75) * 4.0);
}

// Inferno colormap
vec3 getInferno(float t) {
    if (t < 0.25) return mix(vec3(0.0, 0.0, 0.04), vec3(0.34, 0.08, 0.44), t * 4.0);
    else if (t < 0.5) return mix(vec3(0.34, 0.08, 0.44), vec3(0.73, 0.2, 0.38), (t - 0.25) * 4.0);
    else if (t < 0.75) return mix(vec3(0.73, 0.2, 0.38), vec3(0.97, 0.46, 0.21), (t - 0.5) * 4.0);
    else return mix(vec3(0.97, 0.46, 0.21), vec3(0.99, 0.9, 0.65), (t - 0.75) * 4.0);
}

// CoolWarm colormap
vec3 getCoolWarm(float t) {
    if (t < 0.5) return mix(vec3(0.23, 0.30, 0.75), vec3(0.86, 0.86, 0.86), t * 2.0);
    else return mix(vec3(0.86, 0.86, 0.86), vec3(0.70, 0.01, 0.15), (t - 0.5) * 2.0);
}

// Ocean colormap
vec3 getOcean(float t) {
    if (t < 0.5) return mix(vec3(0.0, 0.05, 0.20), vec3(0.0, 0.45, 0.60), t * 2.0);
    else return mix(vec3(0.0, 0.45, 0.60), vec3(0.80, 1.00, 1.00), (t - 0.5) * 2.0);
}

void main() {
    float normHeight = clamp((Height + 1.0) * 0.5, 0.0, 1.0);
    
    vec3 materialDiffuse;
    vec3 norm = normalize(Normal);

    if (uColormapMode == 0) {
        materialDiffuse = getJet(normHeight);
    } else if (uColormapMode == 1) {
        materialDiffuse = getViridis(normHeight);
    } else if (uColormapMode == 2) {
        materialDiffuse = getInferno(normHeight);
    } else if (uColormapMode == 3) {
        materialDiffuse = getCoolWarm(normHeight);
    } else if (uColormapMode == 4) {
        materialDiffuse = getOcean(normHeight);
    } else if (uColormapMode == 5) {
        // Slope Shading
        float slope = 1.0 - max(dot(norm, vec3(0.0, 1.0, 0.0)), 0.0);
        materialDiffuse = mix(vec3(0.15, 0.15, 0.2), vec3(1.0, 0.35, 0.0), slope);
    } else {
        // Contour line overlay on top of Viridis base
        materialDiffuse = getViridis(normHeight);
        
        float density = 4.0;
        float frac = fract(Height * density);
        float dfrac = fwidth(Height * density);
        float lineWeight = smoothstep(1.0 - dfrac, 1.0, frac) + smoothstep(dfrac, 0.0, frac);
        
        materialDiffuse = mix(materialDiffuse, vec3(0.0, 0.0, 0.0), clamp(lineWeight, 0.0, 1.0) * 0.75);
    }
    
    if (uShadingMode == 1) {
        fColor = vec4(materialDiffuse, uAlpha);
    } else {
        vec3 materialAmbient = materialDiffuse * 0.3;
        vec3 materialSpecular = vec3(0.8, 0.8, 0.8);
        float shininess = 16.0;

        vec3 ambient = uLight.ambient * materialAmbient;
        
        vec3 lightDir = normalize(uLight.position - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 diffuse = uLight.diffuse * (diff * materialDiffuse);
        
        vec3 viewDir = normalize(uViewPos - FragPos);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
        vec3 specular = uLight.specular * (spec * materialSpecular);
        
        vec3 resultColor = ambient + diffuse + specular;
        fColor = vec4(resultColor, uAlpha);
    }
}
