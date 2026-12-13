cmake_minimum_required(VERSION 3.16)
project(RG26D1 CXX C)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.4)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

add_executable(game
  src/main.cpp
  src/gl_utils.cpp
  src/optics.cpp
  src/levels.cpp
  src/generator.cpp
  src/text.cpp
  src/confetti.cpp
  extern/glad/src/glad.c)
target_include_directories(game PRIVATE src extern/glad/include)
target_link_libraries(game PRIVATE glfw)

# shaderi se kopiraju pored izvrsnog fajla
add_custom_command(TARGET game POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:game>/shaders)
