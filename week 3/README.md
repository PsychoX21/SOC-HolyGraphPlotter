# Week 3: Transforms & Orbit Camera (Model-View-Projection, Keyboard Controls)

This week, we transition from CPU-based vertex modifications to a proper, GPU-bound 3D graphics pipeline. We implement Model-View-Projection (MVP) matrix mathematics, build an interactive orbit camera using spherical coordinate calculations, and create keyboard controls to adjust rendering parameters at runtime.

## How to Verify
Compile and run:

**Using GNU Make:**
```bash
make
./cube.exe
```

**Using CMake:**
```bash
mkdir build
cd build
cmake ..
cmake --build .
./cube.exe
```

### Keyboard Controls
- **Arrow Keys / A, D, W, S**: Orbit the camera horizontally (`A`/`D`) and vertically (`W`/`S`).
- **Q / E or '-' / '+'**: Zoom the camera Out (`Q`/`-`) and In (`E`/`+`).
- **P**: Toggle between **Perspective** and **Orthographic** projection modes.
- **R**: Reset camera to default parameters.
- **ESC**: Quit the program.

---

## Concepts & Definitions

### 1. Coordinate Spaces (The Vertex Pipeline)
A vertex undergoes several space transformations before landing on screen pixels:
$$\text{Model Space} \xrightarrow{\mathbf{M}} \text{World Space} \xrightarrow{\mathbf{V}} \text{View Space} \xrightarrow{\mathbf{P}} \text{Clip Space} \xrightarrow{\text{Divide by } w} \text{NDC} \xrightarrow{\text{Viewport}} \text{Screen Space}$$

- **Model Space (Local)**: Coordinates relative to the object's local origin.
- **World Space**: Coordinates relative to a global origin common to all objects.
- **View Space (Eye/Camera)**: Coordinates relative to the camera's location and orientation.
- **Clip Space**: Coordinates after applying the projection matrix. Points outside the volume $[-w, w]$ in any axis are clipped.
- **Normalized Device Coordinates (NDC)**: The result of the **Perspective Divide** ($x/w$, $y/w$, $z/w$). Coordinates are now bound between $[-1.0, 1.0]$.
- **Screen Space (Viewport)**: NDC mapped to actual pixels on your monitor.

### 2. View Matrix & Orbit Camera
The **View Matrix** transforms coordinates from World Space to View Space. Instead of moving the camera, we move the entire world in the opposite direction.
- **`glm::lookAt`**: Generates a view matrix from three vectors:
  1. Camera Position (where the camera is).
  2. Target Position (where the camera is looking).
  3. Up Vector (which way is "up", usually $(0, 1, 0)$).
- **Orbit Camera (Spherical Coordinates)**: We place the camera on a virtual sphere of radius $r$ around the origin. Using angles $\theta$ (horizontal) and $\phi$ (vertical), we calculate Cartesian coordinates:
  $$x = r \cos(\phi) \sin(\theta)$$
  $$y = r \sin(\phi)$$
  $$z = r \cos(\phi) \cos(\theta)$$

### 3. Projections: Perspective vs. Orthographic
- **Perspective Projection**: Mimics human vision. Objects further away appear smaller. The view volume is a frustum (a truncated pyramid). Light rays converge at a single focal point.
- **Orthographic Projection**: Size does not change with distance. Parallel lines in 3D space remain parallel in the 2D projection. The view volume is a rectangular box. Used in CAD tools, technical drawings, and 2D games.

### 4. GLSL Uniforms
- **Uniforms** are global variables in GLSL shader programs. Unlike vertex attributes (which vary per vertex), uniform values remain constant for all vertices and fragments during a draw call. They are set from the CPU using functions like `glUniformMatrix4fv` or `glUniform1f` after compiling and binding the shader program.
