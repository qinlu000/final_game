cmake_minimum_required(VERSION 3.15)
project(NeonTankArena VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable FetchContent modules
include(FetchContent)

# --- Dependency: GLFW ---
message(STATUS "Fetching GLFW...")
FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG        3.3.8
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# --- Dependency: GLM ---
message(STATUS "Fetching GLM...")
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        0.9.9.8
)
FetchContent_MakeAvailable(glm)

# --- Dependency: GLAD ---
# We use a cmake-helper for glad or a simplified repo since official glad is a generator.
# Using a reliable mirror or pre-generated repo for common profiles (Core 3.3 or 4.1)
message(STATUS "Fetching GLAD...")
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG        v2.0.4
)
# GLAD usually needs to be installed or configured, but let's see if we can just include it
# If this fails, we might need to manually generate glad files, but let's try this standard repo first.
# Actually, the Dav1dde/glad repo is the generator, not the source. 
# A better approach for a coding assignment is to use a pre-generated glad fork or generate it.
# Let's switch to using a pre-generated GLAD for OpenGL 3.3 Core which is standard.
FetchContent_Declare(
    glad_pregen
    GIT_REPOSITORY https://github.com/Startcode/glad-cmake.git
    GIT_TAG        master 
)
# Note: If this fails, I will instruct the user to provide glad.c/glad.h
FetchContent_MakeAvailable(glad_pregen)


# --- Sources ---
file(GLOB_RECURSE SOURCES "src/*.cpp" "src/*.c")
# Only include glad.c if it's not provided by the library target
# The 'glad-cmake' repo typically provides a 'glad' target.

# --- Executable ---
add_executable(NeonTankArena src/main.cpp)

# --- Linking ---
target_link_libraries(NeonTankArena PRIVATE glfw glm glad)

# --- Include Directories ---
# Public headers live in the local includes/ directory.
target_include_directories(NeonTankArena PRIVATE
    ${PROJECT_SOURCE_DIR}/includes
)

# --- Standard Assets Setup ---
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/assets/textures)
