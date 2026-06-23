#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

GLuint program_id;
GLuint vao;
GLuint vbo;

// Structure for vertex data
struct Vertex {
    float x, y, z;    // Position
    float r, g, b;    // Color
};

// 3 vertices forming a triangle in normalized device coordinates (NDC)
const std::vector<Vertex> vertices = {
    {  0.0f,  0.5f, 0.0f,  1.0f, 0.0f, 0.0f }, // Top (Red)
    { -0.5f, -0.5f, 0.0f,  0.0f, 1.0f, 0.0f }, // Bottom-Left (Green)
    {  0.5f, -0.5f, 0.0f,  0.0f, 0.0f, 1.0f }  // Bottom-Right (Blue)
};

// Shader compilation helper
GLuint initShadersGL(const std::string& vShaderFile, const std::string& fShaderFile) {
    std::ifstream vShaderFileStream(vShaderFile);
    if (!vShaderFileStream.is_open()) {
        std::cerr << "Failed to open vertex shader: " << vShaderFile << std::endl;
        return 0;
    }
    std::stringstream vShaderStream;
    vShaderStream << vShaderFileStream.rdbuf();
    std::string vShaderSourceStr = vShaderStream.str();
    const char* vShaderSource = vShaderSourceStr.c_str();

    std::ifstream fShaderFileStream(fShaderFile);
    if (!fShaderFileStream.is_open()) {
        std::cerr << "Failed to open fragment shader: " << fShaderFile << std::endl;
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

namespace csX75 {
    void error_callback(int error, const char* description) {
        std::cerr << "GLFW Error " << error << ": " << description << std::endl;
    }

    void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
        glViewport(0, 0, width, height);
    }

    void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GL_TRUE);
    }

    void initGL() {
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.1f, 0.1f, 0.12f, 1.0f); // Slate-colored background
    }
}

void initBuffersGL() {
    // Generate and bind VAO
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // Generate and bind VBO
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    
    // Allocate space and upload data
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    // Load shaders
    program_id = initShadersGL("vshader.glsl", "fshader.glsl");
    if (program_id == 0) {
        std::cerr << "Shader setup failed!" << std::endl;
        exit(EXIT_FAILURE);
    }
    glUseProgram(program_id);

    // Attribute pointers: Position
    GLint loc_pos = glGetAttribLocation(program_id, "vPosition");
    if (loc_pos != -1) {
        glEnableVertexAttribArray(loc_pos);
        // Position elements are at the start of Vertex struct (offset 0)
        glVertexAttribPointer(loc_pos, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    }

    // Attribute pointers: Color
    GLint loc_col = glGetAttribLocation(program_id, "vColor");
    if (loc_col != -1) {
        glEnableVertexAttribArray(loc_col);
        // Color elements are offset by 3 floats (sizeof position coords)
        glVertexAttribPointer(loc_col, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
    }
}

void renderGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glUseProgram(program_id);
    glBindVertexArray(vao);
    
    // Draw the triangle with 3 vertices
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

int main() {
    glfwSetErrorCallback(csX75::error_callback);

    if (!glfwInit()) {
        std::cerr << "GLFW Init Failed!" << std::endl;
        return -1;
    }

    // Modern OpenGL context parameters
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(640, 480, "OpenGL First Triangle", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window!" << std::endl;
        glfwTerminate();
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

    while (!glfwWindowShouldClose(window)) {
        renderGL();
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
