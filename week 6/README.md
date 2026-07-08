# Week 6: 3D Surface Plotting (Heightmaps, Analytical Normals, Color-by-Height Shading)

This week, we implement a hardcoded 3D mathematical function plotter to render the surface $z = \sin(x)\cos(y)$. We generate grid vertices, calculate exact analytical surface normals, and use a custom height-dependent color gradient inside the fragment shader.

## How to Verify
Compile and run:

**Using GNU Make:**
```bash
make
./plotter.exe
```

**Using CMake:**
```bash
mkdir build
cd build
cmake ..
cmake --build .
./plotter.exe
```

A window will open displaying the 3D surface $z = \sin(x)\cos(y)$ with a color gradient (blue valleys, purple plains, orange peaks) and Phong lighting highlighting its 3D contours. Use the **Arrow Keys** to orbit the camera.

---

## Concepts & Definitions

### 1. 3D Grid Generation (Heightmaps)
To render a mathematical function $z = f(x, y)$, we sample a regular 2D grid over a bounded domain $[x_{\text{min}}, x_{\text{max}}] \times [y_{\text{min}}, y_{\text{max}}]$:
1. Divide the domain into $N \times N$ discrete coordinates $(x_i, y_j)$.
2. Calculate the height $z_{i, j} = f(x_i, y_j)$ for each point.
3. Construct triangles connecting adjacent grid points (using index buffers / EBOs to share vertices and avoid redundant data).

### 2. Analytical Smooth Normals
For lighting calculations to appear smooth across a curved surface, each vertex must have a normal vector that matches the actual slope of the mathematical function.
* A parametric surface is defined by $\vec{S}(x, y) = (x, y, f(x, y))$.
* The tangent vectors along the $x$ and $y$ axes are the partial derivatives of $\vec{S}$:
  $$\frac{\partial \vec{S}}{\partial x} = \left(1, 0, \frac{\partial f}{\partial x}\right), \quad \frac{\partial \vec{S}}{\partial y} = \left(0, 1, \frac{\partial f}{\partial y}\right)$$
* The normal vector $\vec{N}$ is the cross product of these tangents:
  $$\vec{N} = \frac{\partial \vec{S}}{\partial x} \times \frac{\partial \vec{S}}{\partial y} = \left(-\frac{\partial f}{\partial x}, -\frac{\partial f}{\partial y}, 1\right)$$
* For our function $f(x, y) = \sin(x)\cos(y)$, the derivatives are:
  $$\frac{\partial f}{\partial x} = \cos(x)\cos(y), \quad \frac{\partial f}{\partial y} = -\sin(x)\sin(y)$$
* This gives the exact, smooth normal vector for any point on our surface:
  $$\vec{N} = \text{normalize}\left(-\cos(x)\cos(y), \, \sin(x)\sin(y), \, 1\right)$$

*Why this is better*: Standard engines often estimate normals by averaging the flat normals of adjacent triangles. This requires complex mesh calculations. Analytical normals are mathematically exact, instantaneous to compute, and produce perfectly smooth lighting reflections.

### 3. Color-by-Height Shader
Instead of using a uniform diffuse color for the surface, we pass the local coordinate height ($Z$) to the Fragment Shader:
1. Normalize the height coordinate from range $[-1.0, 1.0]$ to $[0.0, 1.0]$.
2. Use a multi-color gradient mapping inside the shader to mix colors dynamically:
   * **Valleys** (low values): Cyan-Blue
   * **Plains** (middle values): Purple
   * **Peaks** (high values): Gold-Orange
3. We then plug this dynamic color into the Phong lighting equation as our material's diffuse coefficient, combining color-mapping with realistic depth and light rendering.
