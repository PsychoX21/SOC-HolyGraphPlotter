#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <iomanip>
#include <filesystem>
#include <ctime>
#include <cstdint>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "expr.h"
#include "parser.h"

#pragma pack(push, 1)
struct BMPFileHeader {
    uint16_t fileType{0x4D42}; // "BM"
    uint32_t fileSize{0};
    uint16_t reserved1{0};
    uint16_t reserved2{0};
    uint32_t offsetData{54};
};
struct BMPInfoHeader {
    uint32_t size{40};
    int32_t width{0};
    int32_t height{0};
    uint16_t planes{1};
    uint16_t bitCount{24};
    uint32_t compression{0};
    uint32_t sizeImage{0};
    int32_t xPixelsPerMeter{0};
    int32_t yPixelsPerMeter{0};
    uint32_t colorsUsed{0};
    uint32_t colorsImportant{0};
};
#pragma pack(pop)

void saveScreenshotBMP(const std::string& filename, int width, int height) {
    int rowSize = (width * 3 + 3) & ~3;
    std::vector<unsigned char> pixels(width * height * 3);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    
    BMPFileHeader fileHeader;
    BMPInfoHeader infoHeader;
    
    fileHeader.fileSize = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader) + rowSize * height;
    infoHeader.width = width;
    infoHeader.height = height; // OpenGL matches BMP bottom-up layout
    
    std::ofstream out(filename, std::ios::binary);
    if (!out.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }
    
    out.write((char*)&fileHeader, sizeof(fileHeader));
    out.write((char*)&infoHeader, sizeof(infoHeader));
    
    std::vector<unsigned char> row(rowSize, 0);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            row[x * 3 + 0] = pixels[(y * width + x) * 3 + 2]; // B
            row[x * 3 + 1] = pixels[(y * width + x) * 3 + 1]; // G
            row[x * 3 + 2] = pixels[(y * width + x) * 3 + 0]; // R
        }
        out.write((char*)row.data(), rowSize);
    }
    std::cout << "Saved frame: " << filename << std::endl;
}

// Struct representing a dynamic surface
struct Surface {
    std::string equationString;
    Expression* pParsedExpr = nullptr;
    Expression* pDerivX = nullptr;
    Expression* pDerivY = nullptr;
    GLuint vbo = 0;
    GLuint vao = 0;
    GLuint computeProgram = 0;
    bool isVisible = true;
    float heightScale = 1.0f;
};

// Constants and global state
GLuint program_id;
GLuint ebo;
GLsizei num_indices = 0;
std::vector<Surface> surfaces;
size_t selectedSurfaceIndex = 0; // Currently selected surface for modifications

// GIF sequence recording state
bool isRecording = false;
int recordFrameCount = 0;
const int MAX_RECORD_FRAMES = 1200; // 40 seconds at 30 fps

// Camera state (Orbit Camera)
float cameraRadius = 8.0f;
float cameraTheta = 0.8f;
float cameraPhi = 0.6f;

// Time-varying simulation state
bool isPlaying = true;
float timeVal = 0.0f;
float speedMultiplier = 1.0f;

// Toggleable modes
bool useGPU = true; // Tab to toggle
int colormapMode = 0; // C to cycle (0 = Jet, 1 = Viridis, 2 = Inferno, 3 = CoolWarm, 4 = Ocean, 5 = Slope, 6 = Contour)

enum class ShadingMode { Phong, Flat, Wireframe };
ShadingMode currentShadingMode = ShadingMode::Phong;

// Performance timing variables
float lastCpuTimeMs = 0.0f;
float lastGpuTimeMs = 0.0f;

// Uniform locations for rendering program
GLint uMVP_loc;
GLint uModel_loc;
GLint uNormalMatrix_loc;
GLint uViewPos_loc;
GLint uShadingMode_loc;
GLint uColormapMode_loc;
GLint uAlpha_loc;

GLint uLightPos_loc;
GLint uLightAmbient_loc;
GLint uLightDiffuse_loc;
GLint uLightSpecular_loc;

const float xMin = -3.0f, xMax = 3.0f;
const float yMin = -3.0f, yMax = 3.0f;
const unsigned int GRID_SIZE = 256; // 256x256 vertex grid per surface

struct Vertex {
    glm::vec4 position; // 16-byte aligned
    glm::vec4 normal;   // 16-byte aligned
};

// Shader compilation helper
GLuint initShadersGL(const std::string& vShaderFile, const std::string& fShaderFile) {
    std::ifstream vShaderFileStream(vShaderFile);
    if (!vShaderFileStream.is_open()) return 0;
    std::stringstream vShaderStream;
    vShaderStream << vShaderFileStream.rdbuf();
    std::string vShaderSourceStr = vShaderStream.str();
    const char* vShaderSource = vShaderSourceStr.c_str();

    std::ifstream fShaderFileStream(fShaderFile);
    if (!fShaderFileStream.is_open()) return 0;
    std::stringstream fShaderStream;
    fShaderStream << fShaderFileStream.rdbuf();
    std::string fShaderSourceStr = fShaderStream.str();
    const char* fShaderSource = fShaderSourceStr.c_str();

    GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &vShaderSource, NULL);
    glCompileShader(vShader);
    GLint compiled;
    glGetShaderiv(vShader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) return 0;

    GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &fShaderSource, NULL);
    glCompileShader(fShader);
    glGetShaderiv(fShader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) return 0;

    GLuint program = glCreateProgram();
    glAttachShader(program, vShader);
    glAttachShader(program, fShader);
    glLinkProgram(program);

    glDeleteShader(vShader);
    glDeleteShader(fShader);
    return program;
}

// Compute shader compilation helper (returns compiled program ID)
GLuint initComputeShaderGL(const std::string& heightExpr, const std::string& dfdxExpr, const std::string& dfdyExpr) {
    std::ifstream shaderStream("compute_shader.glsl");
    if (!shaderStream.is_open()) {
        std::cerr << "Could not open compute_shader.glsl!" << std::endl;
        return 0;
    }
    std::stringstream sstr;
    sstr << shaderStream.rdbuf();
    std::string code = sstr.str();
    
    // Replace markers in GLSL template
    auto replaceAll = [](std::string& str, const std::string& from, const std::string& to) {
        size_t start_pos = 0;
        while ((start_pos = str.find(from, start_pos)) != std::string::npos) {
            str.replace(start_pos, from.length(), to);
            start_pos += to.length();
        }
    };
    
    replaceAll(code, "<HEIGHT_EXPR>", heightExpr);
    replaceAll(code, "<DFDX_EXPR>", dfdxExpr);
    replaceAll(code, "<DFDY_EXPR>", dfdyExpr);
    
    const char* source = code.c_str();
    GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    
    GLint compiled;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        std::cerr << "Compute Shader compilation failed: " << log << std::endl;
        return 0;
    }
    
    GLuint program = glCreateProgram();
    glAttachShader(program, shader);
    glLinkProgram(program);
    glDeleteShader(shader);
    return program;
}

namespace csX75 {
    void error_callback(int error, const char* description) {
        std::cerr << "GLFW Error " << error << ": " << description << std::endl;
    }

    void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
        glViewport(0, 0, width, height);
    }

    void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
        if (action == GLFW_PRESS) {
            // Number keys 1-9 to select active surface
            if (key >= GLFW_KEY_1 && key <= GLFW_KEY_9) {
                size_t idx = key - GLFW_KEY_1;
                if (idx < surfaces.size()) {
                    selectedSurfaceIndex = idx;
                    std::cout << "Selected Surface: " << idx << " (" << surfaces[idx].equationString << ")" << std::endl;
                }
                return;
            }

            switch(key) {
                case GLFW_KEY_ESCAPE:
                    glfwSetWindowShouldClose(window, GL_TRUE);
                    break;
                case GLFW_KEY_SPACE:
                    isPlaying = !isPlaying;
                    std::cout << "Playback: " << (isPlaying ? "PLAY" : "PAUSE") << std::endl;
                    break;
                case GLFW_KEY_RIGHT_BRACKET: // Speed Up
                    speedMultiplier += 0.2f;
                    std::cout << "Playback Speed: " << speedMultiplier << "x" << std::endl;
                    break;
                case GLFW_KEY_LEFT_BRACKET: // Speed Down
                    speedMultiplier = std::max(0.0f, speedMultiplier - 0.2f);
                    std::cout << "Playback Speed: " << speedMultiplier << "x" << std::endl;
                    break;
                case GLFW_KEY_M: // Toggle Shading Mode
                    if (currentShadingMode == ShadingMode::Phong) {
                        currentShadingMode = ShadingMode::Flat;
                        std::cout << "Shading Mode: FLAT (Unlit)" << std::endl;
                    } else if (currentShadingMode == ShadingMode::Flat) {
                        currentShadingMode = ShadingMode::Wireframe;
                        std::cout << "Shading Mode: WIREFRAME" << std::endl;
                    } else {
                        currentShadingMode = ShadingMode::Phong;
                        std::cout << "Shading Mode: PHONG" << std::endl;
                    }
                    break;
                case GLFW_KEY_TAB: // Toggle CPU vs GPU Computation
                    useGPU = !useGPU;
                    std::cout << "Computation Mode: " << (useGPU ? "GPU COMPUTE SHADER" : "CPU AST LOOP") << std::endl;
                    break;
                case GLFW_KEY_C: // Cycle Colormaps
                    colormapMode = (colormapMode + 1) % 7;
                    if (colormapMode == 0) std::cout << "Colormap: JET (Heatmap)" << std::endl;
                    else if (colormapMode == 1) std::cout << "Colormap: VIRIDIS" << std::endl;
                    else if (colormapMode == 2) std::cout << "Colormap: INFERNO" << std::endl;
                    else if (colormapMode == 3) std::cout << "Colormap: COOLWARM" << std::endl;
                    else if (colormapMode == 4) std::cout << "Colormap: OCEAN" << std::endl;
                    else if (colormapMode == 5) std::cout << "Colormap: SLOPE-BASED" << std::endl;
                    else std::cout << "Colormap: CONTOUR LINES" << std::endl;
                    break;
                case GLFW_KEY_V: // Toggle visibility of selected surface
                    if (selectedSurfaceIndex < surfaces.size()) {
                        surfaces[selectedSurfaceIndex].isVisible = !surfaces[selectedSurfaceIndex].isVisible;
                        std::cout << "Surface " << selectedSurfaceIndex << " Visibility: "
                                  << (surfaces[selectedSurfaceIndex].isVisible ? "VISIBLE" : "HIDDEN") << std::endl;
                    }
                    break;
                case GLFW_KEY_EQUAL: // Increase height scale of selected surface (corresponds to '+' key)
                    if (selectedSurfaceIndex < surfaces.size()) {
                        surfaces[selectedSurfaceIndex].heightScale += 0.1f;
                        std::cout << "Surface " << selectedSurfaceIndex << " Height Scale: "
                                  << surfaces[selectedSurfaceIndex].heightScale << std::endl;
                    }
                    break;
                case GLFW_KEY_MINUS: // Decrease height scale of selected surface
                    if (selectedSurfaceIndex < surfaces.size()) {
                        surfaces[selectedSurfaceIndex].heightScale = std::max(0.0f, surfaces[selectedSurfaceIndex].heightScale - 0.1f);
                        std::cout << "Surface " << selectedSurfaceIndex << " Height Scale: "
                                  << surfaces[selectedSurfaceIndex].heightScale << std::endl;
                    }
                    break;
                case GLFW_KEY_P: { // Save single screenshot
                    int width, height;
                    glfwGetFramebufferSize(window, &width, &height);
                    std::time_t t = std::time(nullptr);
                    char buf[64];
                    std::strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", std::localtime(&t));
                    std::string filename = "screenshot_" + std::string(buf) + ".bmp";
                    saveScreenshotBMP(filename, width, height);
                    break;
                }
                case GLFW_KEY_G: // Toggle GIF sequence recording
                    isRecording = !isRecording;
                    if (isRecording) {
                        recordFrameCount = 0;
                        std::filesystem::create_directory("record");
                        std::cout << "Started recording dynamic frames to 'record/'..." << std::endl;
                    } else {
                        std::cout << "Recording stopped manually." << std::endl;
                    }
                    break;
            }
        }
    }

    void initGL() {
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.1f, 0.1f, 0.13f, 1.0f);
    }
}

void initBuffersGL() {
    // Compile standard render program
    program_id = initShadersGL("vshader.glsl", "fshader.glsl");
    if (program_id == 0) {
        std::cerr << "Shader program setup failed!" << std::endl;
        exit(EXIT_FAILURE);
    }
    glUseProgram(program_id);

    // Bind Uniform locations
    uMVP_loc = glGetUniformLocation(program_id, "uMVP");
    uModel_loc = glGetUniformLocation(program_id, "uModel");
    uNormalMatrix_loc = glGetUniformLocation(program_id, "uNormalMatrix");
    uViewPos_loc = glGetUniformLocation(program_id, "uViewPos");
    uShadingMode_loc = glGetUniformLocation(program_id, "uShadingMode");
    uColormapMode_loc = glGetUniformLocation(program_id, "uColormapMode");
    uAlpha_loc = glGetUniformLocation(program_id, "uAlpha");

    uLightPos_loc = glGetUniformLocation(program_id, "uLight.position");
    uLightAmbient_loc = glGetUniformLocation(program_id, "uLight.ambient");
    uLightDiffuse_loc = glGetUniformLocation(program_id, "uLight.diffuse");
    uLightSpecular_loc = glGetUniformLocation(program_id, "uLight.specular");

    // Load equations from file
    std::cout << "\n--- Loading Equations for Multiple Surfaces ---" << std::endl;
    std::vector<std::string> equations;
    std::ifstream eqFile("equation.txt");
    if (eqFile.is_open()) {
        std::string line;
        while (std::getline(eqFile, line)) {
            // Trim whitespace
            line.erase(0, line.find_first_not_of(" \t\r\n"));
            line.erase(line.find_last_not_of(" \t\r\n") + 1);
            if (!line.empty() && line[0] != '#') {
                equations.push_back(line);
                std::cout << "Loaded Equation: " << line << std::endl;
            }
        }
    }

    // Fallbacks if file not found or empty
    if (equations.empty()) {
        equations.push_back("sin(x - t) * cos(y - t)");
        equations.push_back("0.5 * cos(sqrt(x*x + y*y) - 2.0 * t)");
        std::cout << "No equations loaded from equation.txt. Using fallbacks." << std::endl;
    }

    // Generate shared EBO (indices are the same for all surfaces)
    std::vector<unsigned int> indices;
    for (unsigned int j = 0; j < GRID_SIZE; ++j) {
        for (unsigned int i = 0; i < GRID_SIZE; ++i) {
            unsigned int row1 = j * (GRID_SIZE + 1);
            unsigned int row2 = (j + 1) * (GRID_SIZE + 1);

            indices.push_back(row1 + i);
            indices.push_back(row2 + i);
            indices.push_back(row1 + i + 1);

            indices.push_back(row1 + i + 1);
            indices.push_back(row2 + i);
            indices.push_back(row2 + i + 1);
        }
    }
    num_indices = (GLsizei)indices.size();

    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Initial vertices (mostly flat, evaluated on first frames)
    std::vector<Vertex> initialVertices((GRID_SIZE + 1) * (GRID_SIZE + 1));
    for (unsigned int j = 0; j <= GRID_SIZE; ++j) {
        for (unsigned int i = 0; i <= GRID_SIZE; ++i) {
            float fx = (float)i / (float)GRID_SIZE;
            float fy = (float)j / (float)GRID_SIZE;
            float x = xMin + fx * (xMax - xMin);
            float y = yMin + fy * (yMax - yMin);
            
            unsigned int idx = j * (GRID_SIZE + 1) + i;
            initialVertices[idx].position = glm::vec4(x, y, 0.0f, 1.0f);
            initialVertices[idx].normal = glm::vec4(0.0f, 0.0f, 1.0f, 0.0f);
        }
    }

    // Initialize each surface
    for (size_t s = 0; s < equations.size(); ++s) {
        Surface surf;
        surf.equationString = equations[s];

        try {
            Expression parsedExpr = parseExpression(equations[s]);
            Expression derivX = parsedExpr.differentiate("x");
            Expression derivY = parsedExpr.differentiate("y");

            surf.pParsedExpr = new Expression(parsedExpr);
            surf.pDerivX = new Expression(derivX);
            surf.pDerivY = new Expression(derivY);

            // --- Auto-Normalization routine ---
            // Sample height values on a 16x16 grid at t=0.0 to estimate height span
            float zMin = 99999.0f;
            float zMax = -99999.0f;
            for (int yIdx = 0; yIdx <= 16; ++yIdx) {
                for (int xIdx = 0; xIdx <= 16; ++xIdx) {
                    float fx = (float)xIdx / 16.0f;
                    float fy = (float)yIdx / 16.0f;
                    float x = xMin + fx * (xMax - xMin);
                    float y = yMin + fy * (yMax - yMin);
                    float z = (float)surf.pParsedExpr->evaluate(x, y, 0.0);
                    if (z < zMin) zMin = z;
                    if (z > zMax) zMax = z;
                }
            }
            float span = zMax - zMin;
            const float targetSpan = 1.5f; // Desired visual span height in OpenGL space
            if (span > 0.01f) {
                surf.heightScale = targetSpan / span;
            } else {
                surf.heightScale = 1.0f; // Keep flat scale for constant functions
            }
            std::cout << "Surface " << s << " default heightScale auto-normalized to: " 
                      << surf.heightScale << " (estimated span: [" << zMin << ", " << zMax << "])" << std::endl;

            // Compile custom compute shader for this surface
            surf.computeProgram = initComputeShaderGL(surf.pParsedExpr->toGLSL(), surf.pDerivX->toGLSL(), surf.pDerivY->toGLSL());
            if (surf.computeProgram == 0) {
                std::cerr << "Failed to compile compute shader for surface " << s << std::endl;
                delete surf.pParsedExpr; delete surf.pDerivX; delete surf.pDerivY;
                continue;
            }

            // Create VAO / VBO for this surface
            glGenVertexArrays(1, &surf.vao);
            glBindVertexArray(surf.vao);

            glGenBuffers(1, &surf.vbo);
            glBindBuffer(GL_ARRAY_BUFFER, surf.vbo);
            glBufferData(GL_ARRAY_BUFFER, initialVertices.size() * sizeof(Vertex), initialVertices.data(), GL_DYNAMIC_DRAW);

            // Bind the shared EBO
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);

            // Configure vertex attributes
            GLint loc_pos = glGetAttribLocation(program_id, "vPosition");
            if (loc_pos != -1) {
                glEnableVertexAttribArray(loc_pos);
                glVertexAttribPointer(loc_pos, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
            }

            GLint loc_norm = glGetAttribLocation(program_id, "vNormal");
            if (loc_norm != -1) {
                glEnableVertexAttribArray(loc_norm);
                glVertexAttribPointer(loc_norm, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
            }

            surfaces.push_back(surf);
            std::cout << "Successfully setup Surface " << s << std::endl;

        } catch (const std::exception& e) {
            std::cerr << "Error parsing surface equation [" << equations[s] << "]: " << e.what() << std::endl;
        }
    }

    if (surfaces.empty()) {
        std::cerr << "Error: No valid surfaces could be initialized!" << std::endl;
        exit(EXIT_FAILURE);
    }
}

void renderGL(GLFWwindow* window) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    static float lastFrameTime = 0.0f;
    float currentTime = (float)glfwGetTime();
    float deltaTime = currentTime - lastFrameTime;
    lastFrameTime = currentTime;

    // Update time variable: Use a fixed step of 1/30s when recording to ensure butter-smooth export
    if (isRecording) {
        timeVal += (1.0f / 30.0f) * speedMultiplier;
    } else if (isPlaying) {
        timeVal += deltaTime * speedMultiplier;
    }

    // Double-buffered GPU time queries setup
    static GLuint queries[2] = { 0, 0 };
    static int queryIndex = 0;
    if (queries[0] == 0) {
        glGenQueries(2, queries);
    }

    // --- SURFACE EVALUATION PASS (CPU vs GPU) ---
    if (useGPU) {
        // GPU Compute Shader Mode
        auto cpuStart = std::chrono::high_resolution_clock::now();
        
        glBeginQuery(GL_TIME_ELAPSED, queries[queryIndex]);
        
        for (size_t s = 0; s < surfaces.size(); ++s) {
            auto& surf = surfaces[s];
            if (!surf.isVisible) continue; // Skip math evaluation for hidden surfaces
            
            glUseProgram(surf.computeProgram);
            glUniform1f(glGetUniformLocation(surf.computeProgram, "uTime"), timeVal);
            glUniform1i(glGetUniformLocation(surf.computeProgram, "uGridSize"), GRID_SIZE);
            glUniform1f(glGetUniformLocation(surf.computeProgram, "uXMin"), xMin);
            glUniform1f(glGetUniformLocation(surf.computeProgram, "uXMax"), xMax);
            glUniform1f(glGetUniformLocation(surf.computeProgram, "uYMin"), yMin);
            glUniform1f(glGetUniformLocation(surf.computeProgram, "uYMax"), yMax);
            glUniform1f(glGetUniformLocation(surf.computeProgram, "uHeightScale"), surf.heightScale);
            
            // Bind VBO directly as Shader Storage Buffer (SSBO)
            glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, surf.vbo);
            
            // Dispatch Compute Shader
            GLuint numGroups = (GRID_SIZE + 1 + 15) / 16;
            glDispatchCompute(numGroups, numGroups, 1);
        }
        
        // Block until all compute dispatches finish writing to VBOs
        glMemoryBarrier(GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);
        
        glEndQuery(GL_TIME_ELAPSED);

        auto cpuEnd = std::chrono::high_resolution_clock::now();
        lastCpuTimeMs = std::chrono::duration<float, std::milli>(cpuEnd - cpuStart).count();
    } else {
        // CPU AST Loop Mode
        auto cpuStart = std::chrono::high_resolution_clock::now();
        
        for (size_t s = 0; s < surfaces.size(); ++s) {
            auto& surf = surfaces[s];
            if (!surf.isVisible) continue; // Skip math evaluation for hidden surfaces
            
            std::vector<Vertex> dynamicVertices((GRID_SIZE + 1) * (GRID_SIZE + 1));
            
            for (unsigned int j = 0; j <= GRID_SIZE; ++j) {
                for (unsigned int i = 0; i <= GRID_SIZE; ++i) {
                    float fx = (float)i / (float)GRID_SIZE;
                    float fy = (float)j / (float)GRID_SIZE;
                    float x = xMin + fx * (xMax - xMin);
                    float y = yMin + fy * (yMax - yMin);
                    
                    float z = (float)surf.pParsedExpr->evaluate(x, y, timeVal) * surf.heightScale;
                    float dfdx = (float)surf.pDerivX->evaluate(x, y, timeVal) * surf.heightScale;
                    float dfdy = (float)surf.pDerivY->evaluate(x, y, timeVal) * surf.heightScale;
                    
                    glm::vec3 normal = glm::normalize(glm::vec3(-dfdx, -dfdy, 1.0f));
                    unsigned int idx = j * (GRID_SIZE + 1) + i;
                    dynamicVertices[idx].position = glm::vec4(x, y, z, 1.0f);
                    dynamicVertices[idx].normal = glm::vec4(normal, 0.0f);
                }
            }
            
            // Upload dynamic data to VBO
            glBindBuffer(GL_ARRAY_BUFFER, surf.vbo);
            glBufferSubData(GL_ARRAY_BUFFER, 0, dynamicVertices.size() * sizeof(Vertex), dynamicVertices.data());
        }
        
        auto cpuEnd = std::chrono::high_resolution_clock::now();
        lastCpuTimeMs = std::chrono::duration<float, std::milli>(cpuEnd - cpuStart).count();
        
        // Measure dummy GPU time for CPU mode
        glBeginQuery(GL_TIME_ELAPSED, queries[queryIndex]);
        glEndQuery(GL_TIME_ELAPSED);
    }

    // Read back double-buffered GPU query results from previous frame to avoid stalls
    int otherIndex = 1 - queryIndex;
    GLint available = 0;
    glGetQueryObjectiv(queries[otherIndex], GL_QUERY_RESULT_AVAILABLE, &available);
    if (available) {
        GLuint64 timeElapsed = 0;
        glGetQueryObjectui64v(queries[otherIndex], GL_QUERY_RESULT, &timeElapsed);
        lastGpuTimeMs = (float)timeElapsed / 1000000.0f;
    }
    queryIndex = otherIndex; // Swap buffers

    // Update title bar dynamically with benchmark and selection times
    static float logTimer = 0.0f;
    logTimer += deltaTime;
    if (logTimer > 0.25f) { // Update title 4 times per second
        std::stringstream ss;
        ss << "Holy Graph Plotter | [" << (useGPU ? "GPU Mode" : "CPU Mode")
           << "] CPU: " << std::fixed << std::setprecision(2) << lastCpuTimeMs << "ms"
           << " | GPU: " << lastGpuTimeMs << "ms"
           << " | Selected: Surf " << selectedSurfaceIndex
           << " [Vis: " << (surfaces[selectedSurfaceIndex].isVisible ? "ON" : "OFF")
           << ", Scale: " << surfaces[selectedSurfaceIndex].heightScale << "]";
        glfwSetWindowTitle(window, ss.str().c_str());
        logTimer = 0.0f;
    }

    // --- STANDARD DRAW PASS ---
    glUseProgram(program_id);

    // Smooth Orbit Camera Keyboard controls
    float cameraSpeed = 2.2f;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  cameraTheta -= cameraSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) cameraTheta += cameraSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    cameraPhi += cameraSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  cameraPhi -= cameraSpeed * deltaTime;

    // Camera view setup using sequential rotations
    glm::mat4 view = glm::mat4(1.0f);
    view = glm::translate(view, glm::vec3(0.0f, 0.0f, -cameraRadius));
    view = glm::rotate(view, cameraPhi, glm::vec3(1.0f, 0.0f, 0.0f));
    view = glm::rotate(view, cameraTheta, glm::vec3(0.0f, 1.0f, 0.0f));

    glm::vec3 cameraPos = glm::vec3(glm::inverse(view) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));

    // Centering model rotation
    glm::mat4 model = glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));

    // Projection
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 20.0f);

    glm::mat4 MVP = projection * view * model;
    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));

    // Load matrices
    glUniformMatrix4fv(uMVP_loc, 1, GL_FALSE, glm::value_ptr(MVP));
    glUniformMatrix4fv(uModel_loc, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix3fv(uNormalMatrix_loc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
    glUniform3fv(uViewPos_loc, 1, glm::value_ptr(cameraPos));

    // Static light source slightly raised
    glm::vec3 lightPos = glm::vec3(2.0f, 4.0f, 3.0f);

    // Set Light properties
    glUniform3fv(uLightPos_loc, 1, glm::value_ptr(lightPos));
    glUniform3f(uLightAmbient_loc, 0.2f, 0.2f, 0.2f);
    glUniform3f(uLightDiffuse_loc, 0.8f, 0.8f, 0.8f);
    glUniform3f(uLightSpecular_loc, 1.0f, 1.0f, 1.0f);

    // Calculate how many surfaces are actually visible
    int visibleCount = 0;
    for (const auto& s : surfaces) {
        if (s.isVisible) visibleCount++;
    }

    // Transparency Blending configuration
    if (visibleCount > 1) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUniform1f(uAlpha_loc, 0.6f); // Make surfaces semi-transparent
    } else {
        glDisable(GL_BLEND);
        glUniform1f(uAlpha_loc, 1.0f); // Make single surface opaque
    }

    // Configure shading mode parameters
    if (currentShadingMode == ShadingMode::Wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glUniform1i(uShadingMode_loc, 1);
    } else if (currentShadingMode == ShadingMode::Flat) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glUniform1i(uShadingMode_loc, 1);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glUniform1i(uShadingMode_loc, 0);
    }

    // Render visible surfaces
    for (size_t s = 0; s < surfaces.size(); ++s) {
        auto& surf = surfaces[s];
        if (!surf.isVisible) continue; // Skip rendering hidden surfaces
        
        // Offset the color/palette slightly per surface for distinction
        int surfColormap = (colormapMode + s) % 7;
        glUniform1i(uColormapMode_loc, surfColormap);

        glBindVertexArray(surf.vao);
        glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_INT, 0);
    }

    // Reset polygon and blend states
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_BLEND);

    // Capture frame if sequence recording is active
    if (isRecording) {
        int fbW, fbH;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        
        char filename[128];
        snprintf(filename, sizeof(filename), "record/frame_%04d.bmp", recordFrameCount);
        saveScreenshotBMP(filename, fbW, fbH);
        
        recordFrameCount++;
        if (recordFrameCount >= MAX_RECORD_FRAMES) {
            isRecording = false;
            std::cout << "\nRecording completed! 1200 frames saved in 'record/' directory." << std::endl;
            std::cout << "Use the following command to convert these frames into a high-quality GIF using ffmpeg:" << std::endl;
            std::cout << "  ffmpeg -y -i record/frame_%04d.bmp -vf \"fps=30,scale=800:-1:flags=lanczos\" output.gif\n" << std::endl;
            recordFrameCount = 0;
        }
    }
}

int main() {
    glfwSetErrorCallback(csX75::error_callback);

    if (!glfwInit()) {
        std::cerr << "GLFW Init Failed!" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 800, "Holy Graph Plotter", NULL, NULL);
    if (!window) {
        glfwTerminate();
        std::cerr << "Window creation failed!" << std::endl;
        return -1;
    }
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (GLEW_OK != err) {
        std::cerr << "GLEW Init Failed: " << glewGetErrorString(err) << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    glfwSetKeyCallback(window, csX75::key_callback);
    glfwSetFramebufferSizeCallback(window, csX75::framebuffer_size_callback);

    csX75::initGL();
    initBuffersGL();

    std::cout << "\n=== SURFACE PLOTTER CONTROLS ===" << std::endl;
    std::cout << "Arrow Keys : Orbit camera around the generated 3D surface" << std::endl;
    std::cout << "SPACEBAR   : Play / Pause surface animation" << std::endl;
    std::cout << "[ / ]      : Slow down / Speed up animation rate" << std::endl;
    std::cout << "TAB        : Toggle computation pathway (CPU AST Loop <-> GPU Compute Shader)" << std::endl;
    std::cout << "C          : Cycle Color mapping (Jet -> Viridis -> Inferno -> CoolWarm -> Ocean -> Slope -> Contours)" << std::endl;
    std::cout << "M          : Toggle Shading Mode (Phong -> Flat -> Wireframe)" << std::endl;
    std::cout << "1 - 9 Keys : Select active Surface (0 to 8)" << std::endl;
    std::cout << "V Key      : Toggle Visibility (ON/OFF) of selected surface" << std::endl;
    std::cout << "- / + Keys : Decrease / Increase height scale of selected surface" << std::endl;
    std::cout << "P Key      : Capture single screenshot BMP (saved with timestamp)" << std::endl;
    std::cout << "G Key      : Toggle recording frame sequence to 'record/' (max 1200 frames)" << std::endl;
    std::cout << "ESC        : Close application\n" << std::endl;

    while (glfwWindowShouldClose(window) == 0) {
        renderGL(window);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup resources
    glDeleteBuffers(1, &ebo);
    for (auto& surf : surfaces) {
        glDeleteVertexArrays(1, &surf.vao);
        glDeleteBuffers(1, &surf.vbo);
        glDeleteProgram(surf.computeProgram);
        delete surf.pParsedExpr;
        delete surf.pDerivX;
        delete surf.pDerivY;
    }
    glDeleteProgram(program_id);

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
