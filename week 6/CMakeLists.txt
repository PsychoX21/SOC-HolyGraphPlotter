cmake_minimum_required(VERSION 3.15)
project(Week6Plotter CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(plotter main.cpp)

find_package(OpenGL REQUIRED)
find_package(GLEW QUIET)
find_package(glfw3 QUIET)

if(GLEW_FOUND AND glfw3_FOUND)
    target_link_libraries(plotter PRIVATE OpenGL::GL GLEW::GLEW glfw)
else()
    target_link_libraries(plotter PRIVATE glew32 glfw3 opengl32 gdi32)
endif()
