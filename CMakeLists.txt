cmake_minimum_required(VERSION 3.10)
project(QuantumRenderer)

set(CMAKE_CXX_STANDARD 17)
set(OpenGL_GL_PREFERENCE GLVND)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3  REQUIRED)
find_package(glm    REQUIRED)

add_executable(quantum_renderer src/main.cpp)
target_link_libraries(quantum_renderer OpenGL::GL GLEW::GLEW glfw)
target_include_directories(quantum_renderer PRIVATE ${GLM_INCLUDE_DIRS})
