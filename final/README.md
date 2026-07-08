# Holy Graph Plotter - Dynamic 3D Surface Plotter

A high-performance, interactive 3D mathematical surface plotter built from scratch with C++, OpenGL 4.3, and a custom expression language. It combines a recursive-descent expression parser with GPU compute shaders to animate arbitrary mathematical surfaces in real time.

---

## Build Instructions

**Using GNU Make:**
```bash
make
./dsl_plotter.exe
```

**Using CMake:**
```bash
mkdir build && cd build
cmake ..
cmake --build .
./dsl_plotter.exe
```

Requires: OpenGL 4.3+ capable GPU, GLEW, GLFW3, GLM.

---

## Interactive Controls

| Key | Action |
|-----|--------|
| **Arrow Keys** | Orbit camera around the surface |
| **SPACEBAR** | Play / Pause surface animation |
| **`[` / `]`** | Slow down / Speed up animation rate |
| **`TAB`** | Toggle computation pathway (CPU AST Loop / GPU Compute Shader) |
| **`C`** | Cycle colormap (Jet, Viridis, Inferno, CoolWarm, Ocean, Slope, Contours) |
| **`M`** | Cycle shading mode (Phong, Flat, Wireframe) |
| **`1`-`9`** | Select active surface (Surface 0 to 8) |
| **`V`** | Toggle visibility of the selected surface |
| **`-` / `+`** | Decrease / Increase height scale of the selected surface |
| **`P`** | Capture a single BMP screenshot (timestamped filename) |
| **`G`** | Toggle frame-sequence recording to `record/` (max 1200 frames at fixed 1/30s steps) |
| **`ESC`** | Exit the application |

---

## Expression Language

Equations are loaded at startup from `equation.txt`, one per line. Lines beginning with `#` are treated as comments.

**Supported operators:** `+`, `-`, `*`, `/`, `^` (exponentiation, right-associative)

**Supported functions:** `sin`, `cos`, `tan`, `sqrt`, `exp`, `log` (natural), `abs`

**Supported constants:** `pi` (3.14159...), `e` (2.71828...)

**Variables:** `x`, `y` (spatial), `t` (time)

Example equations:
```
sin(pi * x - t) * cos(pi * y - t)
0.5 * e ^ (-abs(x) - abs(y)) * cos(t)
x ^ 2 - y ^ 2
```

All equations support automatic symbolic differentiation for exact analytical normals (used in Phong lighting).

---

## Architecture

### Multiple Simultaneous Surfaces
- Define any number of equations in `equation.txt`. Each receives its own VAO, VBO, and compiled compute shader.
- All surfaces share a single static Element Buffer Object (EBO), since the grid topology is identical.
- When multiple surfaces are visible, the engine enables alpha blending (0.6 opacity) and offsets each surface's colormap index for visual distinction.

### Auto-Normalization
At startup, the CPU samples each equation on a 16x16 grid at `t=0` to estimate the height range `[zMin, zMax]`. A per-surface `heightScale` is then computed to normalize the visual span to 1.5 OpenGL units, so equations with vastly different magnitudes (e.g. `exp(x)*exp(y)` vs `0.01*sin(x)`) display at comparable sizes. The scale can be adjusted at runtime with `-`/`+`.

### GPU Compute Shader Pipeline
- The C++ AST's `toGLSL()` method generates GLSL code strings for the height function and both partial derivatives.
- These are injected into `compute_shader.glsl` template markers (`<HEIGHT_EXPR>`, `<DFDX_EXPR>`, `<DFDY_EXPR>`) and compiled into a per-surface compute program at startup.
- The surface VBO is bound as a Shader Storage Buffer Object (SSBO, `std430`), so the compute shader writes positions and normals directly into VRAM with zero CPU-to-GPU copies.

### Double-Buffered GPU Profiling
- OpenGL query objects (`GL_TIME_ELAPSED`) measure GPU compute time.
- A double-buffered scheme reads the *previous* frame's result to avoid pipeline stalls.
- Both CPU dispatch time and GPU execution time are displayed in the window title bar, refreshed 4 times per second.

### Colormaps and Shading
Seven colormaps (Jet, Viridis, Inferno, CoolWarm, Ocean, Slope, Contours) are implemented entirely in the fragment shader. The Contour mode overlays anti-aliased topographical lines using `fwidth()`. Three shading modes are available: Phong (full lighting), Flat (unlit colormap), and Wireframe.

### Export
- **Screenshot (P):** Saves the current framebuffer as a 24-bit BMP with a timestamped filename.
- **Frame Sequence (G):** Records up to 1200 frames as `record/frame_0000.bmp` through `frame_1199.bmp`. Simulation advances at a fixed 1/30s per frame regardless of real-time performance, ensuring smooth playback. Convert to GIF with:
  ```bash
  ffmpeg -y -i record/frame_%04d.bmp -vf "fps=30,scale=800:-1:flags=lanczos" output.gif
  ```

### Grid Configuration
Surfaces are evaluated over `x in [-3.0, 3.0]` and `y in [-3.0, 3.0]` on a 256x256 vertex grid (giving ~131K vertices and ~131K triangles per surface). The `Vertex` struct uses `glm::vec4` for both position and normal to satisfy `std430` 16-byte alignment rules.
