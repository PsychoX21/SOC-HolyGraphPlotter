# Holy Graph Plotter

### Summer of Code (SOC) Project

A high-performance, interactive 3D mathematical surface plotter built from scratch using C++, OpenGL, and a custom expression DSL. Type any equation into a text file, and the engine parses it at startup, symbolically differentiates it for smooth normals, and animates it in real time on the GPU.

---

## Project Curriculum

This repository tracks progress week-by-week as we build the math engine, graphics pipeline, and user interface.

### Phase 1: Foundation and Infrastructure
* **[Week 0 - C++ Refresher](week%200/)**
  * Core language features: Lvalue/Rvalue references, RAII pattern, Smart Pointers (`unique_ptr`, `shared_ptr`, `weak_ptr`), Operator and Function Overloading, and Class/Function Templates.
* **[Week 1 - Build and Debugging Infrastructure](week%201/)**
  * Practical usage of version control (`git`), debuggers (`gdb`), build managers (`make`, `cmake`), and runtime memory analysis tools (AddressSanitizer and UndefinedBehaviorSanitizer).

### Phase 2: Graphics Pipeline and Transforms
* **[Week 2 - OpenGL Setup and First Shader](week%202/)**
  * Context creation using GLFW, dynamic extension loading using GLEW, first GLSL vertex and fragment shaders to draw a triangle, and pipeline inspection using RenderDoc.
* **[Week 3 - Transforms and Camera Controls](week%203/)**
  * 3D Math (Model-View-Projection), interactive spherical orbit camera, perspective/orthographic projections, and rendering a smooth-gradient 3D cube.
* **[Week 4 - Interactive Rubik's Cube](week%204/)**
  * Rubik's cube hierarchy (27 independent cubies), layer filtering along axes, smooth rotation animations, and dynamic face coloring (inside black-out).

### Phase 3: Shading, Math DSL, and Runtime Parsing
* **[Week 5 - GLSL Deep Dive](week%205/)**
  * Phong lighting model (Ambient, Diffuse, Specular reflection), vertex normals, uniform buffers, and shader stepping with RenderDoc.
* **[Week 6 - Hardcoded Surface Plotter](week%206/)**
  * Generating mesh vertices from a formula (z = sin(x)*cos(y)), calculating smooth normals per-vertex, and rendering with a height-mapped color fragment shader.
* **[Weeks 7-8 - C++ Math DSL and Parsing](week%207-8/)**
  * Designing the expression tree AST, building the operator-overloaded C++ DSL, and implementing a runtime recursive descent expression parser with symbolic differentiation.

### Phase 4: Dynamics, Performance, and Export
* **[Final - Dynamic Surface Plotter (Week 9)](final/)**
  * Driving surface graphs dynamically over time using variable `t`. GPU compute shader pipeline with zero-copy SSBOs and double-buffered profiling queries. Multiple simultaneous surfaces with auto-normalization, per-surface controls, and transparent alpha blending. Seven colormaps (Jet, Viridis, Inferno, CoolWarm, Ocean, Slope, Contours), three shading modes (Phong, Flat, Wireframe), BMP screenshot capture, and frame-sequence recording for GIF export. Expanded math library supporting `+`, `-`, `*`, `/`, `^`, seven functions (`sin`, `cos`, `tan`, `sqrt`, `exp`, `log`, `abs`), and constants `pi` and `e`.

---

## Stretch Goals Completed

* **Performance Pass**: Compute shaders for GPU-side equation evaluation, double-buffered GPU timer queries, CPU vs. GPU profiling displayed in the title bar.
* **Bonus Checkpoint**: Multiple simultaneous surfaces with auto-normalization, per-surface visibility and height scale controls, screenshot/GIF frame export, and a shader gallery (seven colormaps including contour lines and gradient-magnitude slope shading).

---

## Mentors
* **Balaji**
* **Vishwaajith**
