cmake_minimum_required(VERSION 3.15)
project(Week1Tasks C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable debug symbols by default
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Option to enable Address/Undefined-Behavior Sanitizers
option(ENABLE_SANITIZERS "Enable Address and Undefined Behavior Sanitizers" ON)

# Configure targets
add_executable(crash_demo crash.c)

add_executable(sanitizer_demo sanitizer_demo.cpp)

if(ENABLE_SANITIZERS)
    if(MSVC)
        # MSVC Sanitizer support (requires ASan components in Visual Studio)
        target_compile_options(sanitizer_demo PRIVATE /fsanitize=address)
    else()
        # GCC/Clang Sanitizer support
        target_compile_options(sanitizer_demo PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(sanitizer_demo PRIVATE -fsanitize=address,undefined)
    endif()
endif()
