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
GLuint program_id;
GLuint vao;
GLuint vbo;
GLuint ebo;
GLsizei num_indices = 0;

// Camera state (Orbit Camera)
float cameraRadius = 3.0f;
float cameraTheta = 0.6f;
float cameraPhi = 0.3f;

// Uniform locations
GLint uMVP_loc;
GLint uModel_loc;
GLint uNormalMatrix_loc;
GLint uViewPos_loc;

GLint uLightPos_loc;
GLint uLightAmbient_loc;
GLint uLightDiffuse_loc;
GLint uLightSpecular_loc;

GLint uMatAmbient_loc;
GLint uMatDiffuse_loc;
GLint uMatSpecular_loc;
GLint uMatShininess_loc;

// Struct for vertex
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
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
        glClearColor(0.1f, 0.1f, 0.13f, 1.0f); // Sleek modern background
    }
}

void initBuffersGL() {
    // Generate UV Sphere vertices
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    const unsigned int X_SEGMENTS = 64;
    const unsigned int Y_SEGMENTS = 64;
    const float PI = 3.14159265359f;

    for (unsigned int y = 0; y <= Y_SEGMENTS; ++y) {
        for (unsigned int x = 0; x <= X_SEGMENTS; ++x) {
            float xSegment = (float)x / (float)X_SEGMENTS;
            float ySegment = (float)y / (float)Y_SEGMENTS;
            float xPos = std::cos(xSegment * 2.0f * PI) * std::sin(ySegment * PI);
            float yPos = std::cos(ySegment * PI);
            float zPos = std::sin(xSegment * 2.0f * PI) * std::sin(ySegment * PI);

            Vertex v;
            v.position = glm::vec3(xPos, yPos, zPos);
            v.normal = glm::vec3(xPos, yPos, zPos); // Unit sphere normal is the position vector
            vertices.push_back(v);
        }
    }

    for (unsigned int y = 0; y < Y_SEGMENTS; ++y) {
        for (unsigned int x = 0; x < X_SEGMENTS; ++x) {
            indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
            indices.push_back(y * (X_SEGMENTS + 1) + x);
            indices.push_back(y * (X_SEGMENTS + 1) + x + 1);

            indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
            indices.push_back(y * (X_SEGMENTS + 1) + x + 1);
            indices.push_back((y + 1) * (X_SEGMENTS + 1) + x + 1);
        }
    }
    num_indices = (GLsizei)indices.size();

    // Setup VAO, VBO, EBO
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Compile Shaders
    program_id = initShadersGL("vshader.glsl", "fshader.glsl");
    if (program_id == 0) {
        std::cerr << "Shader program setup failed!" << std::endl;
        exit(EXIT_FAILURE);
    }
    glUseProgram(program_id);

    // Attributes
    GLint loc_pos = glGetAttribLocation(program_id, "vPosition");
    if (loc_pos != -1) {
        glEnableVertexAttribArray(loc_pos);
        glVertexAttribPointer(loc_pos, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    }

    GLint loc_norm = glGetAttribLocation(program_id, "vNormal");
    if (loc_norm != -1) {
        glEnableVertexAttribArray(loc_norm);
        glVertexAttribPointer(loc_norm, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    }

    // Bind Uniform locations
    uMVP_loc = glGetUniformLocation(program_id, "uMVP");
    uModel_loc = glGetUniformLocation(program_id, "uModel");
    uNormalMatrix_loc = glGetUniformLocation(program_id, "uNormalMatrix");
    uViewPos_loc = glGetUniformLocation(program_id, "uViewPos");

    uLightPos_loc = glGetUniformLocation(program_id, "uLight.position");
    uLightAmbient_loc = glGetUniformLocation(program_id, "uLight.ambient");
    uLightDiffuse_loc = glGetUniformLocation(program_id, "uLight.diffuse");
    uLightSpecular_loc = glGetUniformLocation(program_id, "uLight.specular");

    uMatAmbient_loc = glGetUniformLocation(program_id, "uMaterial.ambient");
    uMatDiffuse_loc = glGetUniformLocation(program_id, "uMaterial.diffuse");
    uMatSpecular_loc = glGetUniformLocation(program_id, "uMaterial.specular");
    uMatShininess_loc = glGetUniformLocation(program_id, "uMaterial.shininess");
}

void renderGL(GLFWwindow* window) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    static float lastFrameTime = 0.0f;
    float currentTime = (float)glfwGetTime();
    float deltaTime = currentTime - lastFrameTime;
    lastFrameTime = currentTime;

    // Smooth Orbit Camera keyboard handler
    float cameraSpeed = 2.2f;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  cameraTheta -= cameraSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) cameraTheta += cameraSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    cameraPhi += cameraSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  cameraPhi -= cameraSpeed * deltaTime;

    // Camera view setup
    glm::mat4 view = glm::mat4(1.0f);
    view = glm::translate(view, glm::vec3(0.0f, 0.0f, -cameraRadius));
    view = glm::rotate(view, cameraPhi, glm::vec3(1.0f, 0.0f, 0.0f));
    view = glm::rotate(view, cameraTheta, glm::vec3(0.0f, 1.0f, 0.0f));

    // Retrieve camera position in World space for specular calculation
    // Since view = translation * rotationX * rotationY, view^-1 * (0,0,0,1) gives camera pos in world
    glm::vec3 cameraPos = glm::vec3(glm::inverse(view) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));

    // Model transformation: static sphere at center
    glm::mat4 model = glm::mat4(1.0f);

    // Projection
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 10.0f);

    glm::mat4 MVP = projection * view * model;
    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));

    // Load static matrices/vectors to shader
    glUniformMatrix4fv(uMVP_loc, 1, GL_FALSE, glm::value_ptr(MVP));
    glUniformMatrix4fv(uModel_loc, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix3fv(uNormalMatrix_loc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
    glUniform3fv(uViewPos_loc, 1, glm::value_ptr(cameraPos));

    // Dynamic light orbiting around the sphere
    float lightAngle = (float)glfwGetTime() * 0.8f;
    glm::vec3 lightPos = glm::vec3(1.8f * std::cos(lightAngle), 1.0f, 1.8f * std::sin(lightAngle));

    // Set Light properties
    glUniform3fv(uLightPos_loc, 1, glm::value_ptr(lightPos));
    glUniform3f(uLightAmbient_loc, 0.15f, 0.15f, 0.15f); // Dim white ambient
    glUniform3f(uLightDiffuse_loc, 0.8f, 0.8f, 0.8f);    // Bright white diffuse
    glUniform3f(uLightSpecular_loc, 1.0f, 1.0f, 1.0f);   // Strong white specular highlight

    // Set Material properties (Emerald-like or Gold-like material)
    glUniform3f(uMatAmbient_loc, 0.1f, 0.18725f, 0.1745f);
    glUniform3f(uMatDiffuse_loc, 0.396f, 0.74151f, 0.69102f); // Emerald base green
    glUniform3fv(uMatSpecular_loc, 1, glm::value_ptr(glm::vec3(0.628281f)));
    glUniform1f(uMatShininess_loc, 32.0f);

    // Draw
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_INT, 0);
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

    GLFWwindow* window = glfwCreateWindow(700, 700, "OpenGL Phong Lighting Deep-Dive", NULL, NULL);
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

    std::cout << "\n=== PHONG LIGHTING CONTROLS ===" << std::endl;
    std::cout << "Arrow Keys : Orbit camera around the illuminated sphere" << std::endl;
    std::cout << "ESC        : Close application\n" << std::endl;

    while (glfwWindowShouldClose(window) == 0) {
        renderGL(window);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glDeleteProgram(program_id);

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
