cmake_minimum_required(VERSION 3.16)
project(RG26D1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# GLFW je u folderu external/glfw (ne treba internet)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(external/glfw)

# GLAD (OpenGL 3.3 Core) kao staticka biblioteka
add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad PUBLIC external/glad/include)

add_executable(game
  src/main.cpp
  src/gl_utils.cpp
  src/optics.cpp
  src/levels.cpp
  src/text.cpp
  src/confetti.cpp)
target_include_directories(game PRIVATE src)
target_link_libraries(game PRIVATE glfw glad ${CMAKE_DL_LIBS})

# apsolutna putanja do sejdera: igra radi iz bilo kog foldera
target_compile_definitions(game PRIVATE
  RG_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders")
