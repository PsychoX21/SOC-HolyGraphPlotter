#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cmath>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// Constants and global state
const int num_vertices = 36;
GLuint program_id;
GLuint vao;
GLuint vbo;
GLint uMVP_loc;

// Camera state (Orbit Camera)
float cameraRadius = 2.5f;
float cameraTheta = 0.0f; // Horizontal angle (radians)
float cameraPhi = 0.0f;   // Vertical angle (radians)

bool usePerspective = true;

// 8 corner vertices of a cube
glm::vec4 positions[8] = {
    glm::vec4(-0.5f, -0.5f,  0.5f, 1.0f), // 0: Left, Bottom, Front
    glm::vec4(-0.5f,  0.5f,  0.5f, 1.0f), // 1: Left, Top, Front
    glm::vec4( 0.5f,  0.5f,  0.5f, 1.0f), // 2: Right, Top, Front
    glm::vec4( 0.5f, -0.5f,  0.5f, 1.0f), // 3: Right, Bottom, Front
    glm::vec4(-0.5f, -0.5f, -0.5f, 1.0f), // 4: Left, Bottom, Back
    glm::vec4(-0.5f,  0.5f, -0.5f, 1.0f), // 5: Left, Top, Back
    glm::vec4( 0.5f,  0.5f, -0.5f, 1.0f), // 6: Right, Top, Back
    glm::vec4( 0.5f, -0.5f, -0.5f, 1.0f), // 7: Right, Bottom, Back
};

// RGBA colors for the 8 corner vertices (matching positions for a perfect spatial gradient)
glm::vec4 colors[8] = {
    glm::vec4(0.0f, 0.0f, 1.0f, 1.0f), // 0: Blue
    glm::vec4(0.0f, 1.0f, 1.0f, 1.0f), // 1: Cyan
    glm::vec4(1.0f, 1.0f, 1.0f, 1.0f), // 2: White
    glm::vec4(1.0f, 0.0f, 1.0f, 1.0f), // 3: Magenta
    glm::vec4(0.0f, 0.0f, 0.0f, 1.0f), // 4: Black
    glm::vec4(0.0f, 1.0f, 0.0f, 1.0f), // 5: Green
    glm::vec4(1.0f, 1.0f, 0.0f, 1.0f), // 6: Yellow
    glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), // 7: Red
};

glm::vec4 v_positions[num_vertices];
glm::vec4 v_colors[num_vertices];
int tri_idx = 0;

// Helper to compile shaders
GLuint initShadersGL(const std::string& vShaderFile, const std::string& fShaderFile) {
    std::ifstream vShaderFileStream(vShaderFile);
    if (!vShaderFileStream.is_open()) {
        std::cerr << "Failed to open vertex shader file: " << vShaderFile << std::endl;
        return 0;
    }
    std::stringstream vShaderStream;
    vShaderStream << vShaderFileStream.rdbuf();
    std::string vShaderSourceStr = vShaderStream.str();
    const char* vShaderSource = vShaderSourceStr.c_str();

    std::ifstream fShaderFileStream(fShaderFile);
    if (!fShaderFileStream.is_open()) {
        std::cerr << "Failed to open fragment shader file: " << fShaderFile << std::endl;
        return 0;
    }
    std::stringstream fShaderStream;
    fShaderStream << fShaderFileStream.rdbuf();
    std::string fShaderSourceStr = fShaderStream.str();
    const char* fShaderSource = fShaderSourceStr.c_str();

    GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &vShaderSource, NULL);
    glCompileShader(vShader);
    GLint compiled;
    glGetShaderiv(vShader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint logSize = 0;
        glGetShaderiv(vShader, GL_INFO_LOG_LENGTH, &logSize);
        std::vector<char> errorLog(logSize);
        glGetShaderInfoLog(vShader, logSize, &logSize, &errorLog[0]);
        std::cerr << "Vertex shader compile error: " << std::string(errorLog.begin(), errorLog.end()) << std::endl;
        return 0;
    }

    GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &fShaderSource, NULL);
    glCompileShader(fShader);
    glGetShaderiv(fShader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint logSize = 0;
        glGetShaderiv(fShader, GL_INFO_LOG_LENGTH, &logSize);
        std::vector<char> errorLog(logSize);
        glGetShaderInfoLog(fShader, logSize, &logSize, &errorLog[0]);
        std::cerr << "Fragment shader compile error: " << std::string(errorLog.begin(), errorLog.end()) << std::endl;
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vShader);
    glAttachShader(program, fShader);
    glLinkProgram(program);

    GLint linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        GLint logSize = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logSize);
        std::vector<char> errorLog(logSize);
        glGetProgramInfoLog(program, logSize, &logSize, &errorLog[0]);
        std::cerr << "Shader program linking error: " << std::string(errorLog.begin(), errorLog.end()) << std::endl;
        return 0;
    }

    glDeleteShader(vShader);
    glDeleteShader(fShader);

    return program;
}

// quad defines two triangles for each face and assigns colors to the vertices
void quad(int a, int b, int c, int d) {
    v_colors[tri_idx] = colors[a]; v_positions[tri_idx] = positions[a]; tri_idx++;
    v_colors[tri_idx] = colors[b]; v_positions[tri_idx] = positions[b]; tri_idx++;
    v_colors[tri_idx] = colors[c]; v_positions[tri_idx] = positions[c]; tri_idx++;
    v_colors[tri_idx] = colors[a]; v_positions[tri_idx] = positions[a]; tri_idx++;
    v_colors[tri_idx] = colors[c]; v_positions[tri_idx] = positions[c]; tri_idx++;
    v_colors[tri_idx] = colors[d]; v_positions[tri_idx] = positions[d]; tri_idx++;
}

// define 12 triangles: 36 vertices and 36 colors
void colorcube(void) {
    quad( 0, 3, 2, 1 ); // Front (Z = 0.5)
    quad( 2, 3, 7, 6 ); // Right (X = 0.5)
    quad( 1, 2, 6, 5 ); // Top (Y = 0.5)
    quad( 0, 4, 7, 3 ); // Bottom (Y = -0.5)
    quad( 5, 6, 7, 4 ); // Back (Z = -0.5)
    quad( 4, 0, 1, 5 ); // Left (X = -0.5)
}

namespace csX75 {
    void error_callback(int error, const char* description) {
        std::cerr << "GLFW Error " << error << ": " << description << std::endl;
    }

    void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
        glViewport(0, 0, width, height);
    }

    void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
        if (action == GLFW_PRESS || action == GLFW_REPEAT) {
            switch(key) {
                case GLFW_KEY_ESCAPE:
                    glfwSetWindowShouldClose(window, GL_TRUE);
                    break;
                case GLFW_KEY_E: // Zoom In
                case GLFW_KEY_EQUAL:
                    cameraRadius -= 0.1f;
                    if (cameraRadius < 1.0f) cameraRadius = 1.0f;
                    break;
                case GLFW_KEY_Q: // Zoom Out
                case GLFW_KEY_MINUS:
                    cameraRadius += 0.1f;
                    break;
                case GLFW_KEY_P: // Toggle Projection
                    if (action == GLFW_PRESS) {
                        usePerspective = !usePerspective;
                        std::cout << "Switched to " << (usePerspective ? "Perspective" : "Orthographic") << " projection." << std::endl;
                    }
                    break;
                case GLFW_KEY_R: // Reset
                    cameraRadius = 2.5f;
                    cameraTheta = 0.0f;
                    cameraPhi = 0.0f;
                    usePerspective = true;
                    std::cout << "Reset camera." << std::endl;
                    break;
            }
        }
    }

    void initGL() {
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.12f, 0.12f, 0.16f, 1.0f); // Slate-colored background
    }
}

void initBuffersGL() {
    colorcube();

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(GL_ARRAY_BUFFER, sizeof(v_positions) + sizeof(v_colors), NULL, GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(v_positions), v_positions);
    glBufferSubData(GL_ARRAY_BUFFER, sizeof(v_positions), sizeof(v_colors), v_colors);

    program_id = initShadersGL("vshader.glsl", "fshader.glsl");
    if (program_id == 0) {
        std::cerr << "Shader program creation failed!" << std::endl;
        exit(EXIT_FAILURE);
    }
    glUseProgram(program_id);

    GLint loc_pos = glGetAttribLocation(program_id, "vPosition");
    if (loc_pos != -1) {
        glEnableVertexAttribArray(loc_pos);
        glVertexAttribPointer(loc_pos, 4, GL_FLOAT, GL_FALSE, 0, (void*)0);
    }

    GLint loc_col = glGetAttribLocation(program_id, "vColor");
    if (loc_col != -1) {
        glEnableVertexAttribArray(loc_col);
        glVertexAttribPointer(loc_col, 4, GL_FLOAT, GL_FALSE, 0, (void*)sizeof(v_positions));
    }

    uMVP_loc = glGetUniformLocation(program_id, "uMVP");
}

void renderGL(GLFWwindow* window) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Dynamic timer to handle frame-rate independent camera controls
    static float lastFrameTime = 0.0f;
    float currentTime = (float)glfwGetTime();
    float deltaTime = currentTime - lastFrameTime;
    lastFrameTime = currentTime;

    // Smooth camera orbit on holding arrow keys or WASD
    float cameraSpeed = 2.2f; // radians per second
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        cameraTheta -= cameraSpeed * deltaTime;
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        cameraTheta += cameraSpeed * deltaTime;
    }
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        cameraPhi += cameraSpeed * deltaTime;
    }
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        cameraPhi -= cameraSpeed * deltaTime;
    }

    // Camera view setup using sequential rotations for natural wrapping
    glm::mat4 view = glm::mat4(1.0f);
    view = glm::translate(view, glm::vec3(0.0f, 0.0f, -cameraRadius));
    view = glm::rotate(view, cameraPhi, glm::vec3(1.0f, 0.0f, 0.0f));
    view = glm::rotate(view, cameraTheta, glm::vec3(0.0f, 1.0f, 0.0f));

    // Model Matrix (Static Cube at Origin)
    glm::mat4 model = glm::mat4(1.0f);

    // Projection Matrix
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    float aspect = (float)width / (float)height;

    glm::mat4 projection;
    if (usePerspective) {
        projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 10.0f);
    } else {
        float scale = cameraRadius * 0.4f;
        projection = glm::ortho(-aspect * scale, aspect * scale, -scale, scale, 0.1f, 10.0f);
    }

    // Combine matrices
    glm::mat4 MVP = projection * view * model;

    // Send combined matrix to shader
    glUniformMatrix4fv(uMVP_loc, 1, GL_FALSE, glm::value_ptr(MVP));

    glDrawArrays(GL_TRIANGLES, 0, num_vertices);
}

int main() {
    glfwSetErrorCallback(csX75::error_callback);

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW!" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(600, 600, "OpenGL Orbit Camera & Transforms", NULL, NULL);
    if (!window) {
        glfwTerminate();
        std::cerr << "Failed to create GLFW window!" << std::endl;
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

    std::cout << "\n=== KEYBOARD CONTROLS ===" << std::endl;
    std::cout << "Arrow Keys / WASD  : Orbit Camera" << std::endl;
    std::cout << "Q / E or '-' / '+' : Zoom Out / Zoom In" << std::endl;
    std::cout << "P                  : Toggle Perspective / Orthographic" << std::endl;
    std::cout << "R                  : Reset Camera View" << std::endl;
    std::cout << "ESC                : Close Application\n" << std::endl;

    while (glfwWindowShouldClose(window) == 0) {
        renderGL(window);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program_id);

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
