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

# --- Sources ---
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp" "src/*.c")

# --- Executable ---
add_executable(NeonTankArena ${SOURCES})

# --- Linking ---
target_link_libraries(NeonTankArena PRIVATE glfw glm)

# --- Include Directories ---
# Public headers live in the local includes/ directory.
target_include_directories(NeonTankArena PRIVATE
    ${PROJECT_SOURCE_DIR}/includes
)

# --- Standard Assets Setup ---
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/assets/textures)
