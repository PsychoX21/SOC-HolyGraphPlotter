# Week 5: GLSL Deep Dive (Phong Lighting, Per-Vertex Normals, Uniform Structs)

This week focuses on mathematical light reflection models to simulate 3D volume, shininess, and materials. We render a smoothly tesselated UV sphere and apply the Phong lighting model on the GPU, passing complex structures to shaders.

## How to Verify
Compile and run the program:

**Using GNU Make:**
```bash
make
./phong.exe
```

**Using CMake:**
```bash
mkdir build
cd build
cmake ..
cmake --build .
./phong.exe
```

A window will open rendering an emerald-green sphere with an active white light source orbiting it, creating dynamic specular highlights. Use the **Arrow Keys** to orbit the camera.

---

## Concepts & Definitions

### 1. The Phong Reflection Model
The Phong model divides light interaction on a surface into three distinct components:

$$\text{Intensity} = \text{Ambient} + \text{Diffuse} + \text{Specular}$$

* **Ambient Light**: Simulates global illumination (light scattered everywhere in the scene). It is constant and depends only on the light's ambient strength and the material's ambient coefficient:
  $$\text{Ambient} = \mathbf{L}_a \times \mathbf{M}_a$$
* **Diffuse Light**: Simulates the directional scattering of light off rough surfaces. It is brightest when the surface face normal $\mathbf{N}$ points directly toward the light source direction $\mathbf{L}$. Modeled using Lambertian cosine law:
  $$\text{Diffuse} = \mathbf{L}_d \times (\max(\mathbf{N} \cdot \mathbf{L}, 0) \times \mathbf{M}_d)$$
* **Specular Light**: Simulates the mirror-like reflections that create shiny highlights. It depends on the view direction $\mathbf{V}$ and the perfect reflection vector of the light ray off the normal $\mathbf{R} = \text{reflect}(-\mathbf{L}, \mathbf{N})$. The sharpness of the highlight is controlled by a shininess exponent $s$:
  $$\text{Specular} = \mathbf{L}_s \times (\max(\mathbf{R} \cdot \mathbf{V}, 0)^s \times \mathbf{M}_s)$$

### 2. Shading Techniques: Flat, Gouraud, and Phong
* **Flat Shading**: Evaluates lighting once per polygon face. All pixels on the polygon have the same color, producing a faceted appearance.
* **Gouraud Shading (Per-Vertex Shading)**: Evaluates lighting calculations inside the Vertex Shader. The vertex colors are then interpolated across the face. This is computationally fast but fails to capture sharp specular highlights inside large polygons.
* **Phong Shading (Per-Fragment Shading)**: Injects per-vertex normals into the pipeline. The normals are interpolated across the face by the rasterizer, and the actual lighting formulas are evaluated *per-pixel* inside the Fragment Shader. This is the modern standard for high-quality rendering.

### 3. GLSL Uniform Structs
Instead of uploading dozens of individual flat float parameters, GLSL allows grouping parameters into structs:
```glsl
struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform Light uLight;
```
From C++, we reference member variables using dot notation paths (e.g., `glGetUniformLocation(program, "uLight.position")`).

---

## RenderDoc Shader Stepping
To debug your mathematical lighting equations directly on the GPU:
1. Capture a frame containing your shaded object in RenderDoc.
2. Go to the **Texture Viewer** tab and select the Output Framebuffer.
3. Hover over a pixel on the sphere, right-click, and choose **History** or look at the **Pixel Debug** section in the bottom status panel.
4. Click **Debug** to launch the Shader Debugger.
5. You can now step through the fragment shader line-by-line, inspect local variable states (like the dot products or reflection vectors), and verify the exact values of your uniforms.
