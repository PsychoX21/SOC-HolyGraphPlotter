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

#include "expr.h"
#include "parser.h"

// Constants and global state
GLuint program_id;
GLuint vao;
GLuint vbo;
GLuint ebo;
GLsizei num_indices = 0;

// Camera state (Orbit Camera)
float cameraRadius = 8.0f;
float cameraTheta = 0.8f;
float cameraPhi = 0.6f;

// Uniform locations
GLint uMVP_loc;
GLint uModel_loc;
GLint uNormalMatrix_loc;
GLint uViewPos_loc;

GLint uLightPos_loc;
GLint uLightAmbient_loc;
GLint uLightDiffuse_loc;
GLint uLightSpecular_loc;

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
        glClearColor(0.1f, 0.1f, 0.13f, 1.0f); // Sleek background
    }
}

void initBuffersGL() {
    // 1. C++ DSL Demo (Week 7)
    std::cout << "\n--- C++ DSL Demonstration ---" << std::endl;
    Expression x_dsl("x");
    Expression y_dsl("y");
    Expression dsl_expr = sin(x_dsl) * cos(y_dsl) + 0.5 * x_dsl;
    std::cout << "Built DSL Expression in C++ code: " << dsl_expr.toString() << std::endl;
    std::cout << "Evaluated DSL at (x=1, y=2): " << dsl_expr.evaluate(1.0, 2.0, 0.0) << std::endl;

    // 2. Runtime String Parser (Week 8)
    std::cout << "\n--- Runtime String Parser ---" << std::endl;
    std::string equationString = "sin(x) * cos(y)"; // Fallback
    std::ifstream eqFile("equation.txt");
    if (eqFile.is_open()) {
        std::getline(eqFile, equationString);
        std::cout << "Loaded Equation from equation.txt: " << equationString << std::endl;
    } else {
        std::cout << "equation.txt not found. Using default: " << equationString << std::endl;
    }

    Expression parsedExpr = dsl_expr; // default to dsl_expr
    try {
        parsedExpr = parseExpression(equationString);
        std::cout << "Successfully parsed runtime expression: " << parsedExpr.toString() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Parser Error: " << e.what() << "\nUsing DSL fallback." << std::endl;
    }

    // 3. Symbolic Differentiation (Week 7/8 Bonus)
    Expression derivX = parsedExpr.differentiate("x");
    Expression derivY = parsedExpr.differentiate("y");
    std::cout << "Symbolic derivative df/dx: " << derivX.toString() << std::endl;
    std::cout << "Symbolic derivative df/dy: " << derivY.toString() << std::endl;

    // Generate Surface Plotter mesh from the parsed expression
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    
    const float xMin = -3.0f, xMax = 3.0f;
    const float yMin = -3.0f, yMax = 3.0f;
    const unsigned int GRID_SIZE = 128;

    for (unsigned int j = 0; j <= GRID_SIZE; ++j) {
        for (unsigned int i = 0; i <= GRID_SIZE; ++i) {
            float fx = (float)i / (float)GRID_SIZE;
            float fy = (float)j / (float)GRID_SIZE;
            float x = xMin + fx * (xMax - xMin);
            float y = yMin + fy * (yMax - yMin);
            
            // Evaluate height from the parsed runtime AST
            float z = (float)parsedExpr.evaluate(x, y, 0.0);

            // Evaluate derivatives using symbolic AST differentiation nodes
            float dfdx = (float)derivX.evaluate(x, y, 0.0);
            float dfdy = (float)derivY.evaluate(x, y, 0.0);
            
            // Normal points along (-dfdx, -dfdy, 1)
            glm::vec3 normal = glm::normalize(glm::vec3(-dfdx, -dfdy, 1.0f));

            Vertex v;
            v.position = glm::vec3(x, y, z);
            v.normal = normal;
            vertices.push_back(v);
        }
    }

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

    // Setup Buffers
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
}

void renderGL(GLFWwindow* window) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    static float lastFrameTime = 0.0f;
    float currentTime = (float)glfwGetTime();
    float deltaTime = currentTime - lastFrameTime;
    lastFrameTime = currentTime;

    // Smooth Orbit Camera Keyboard controls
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

    glm::vec3 cameraPos = glm::vec3(glm::inverse(view) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));

    // Centering the mesh by rotating it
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

    GLFWwindow* window = glfwCreateWindow(800, 800, "OpenGL Mathematical DSL Graph Plotter", NULL, NULL);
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
