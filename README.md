# Neon Tank Arena - Build Instructions

## Project Requirements
*   **CMake** (3.15+)
*   **C++ Compiler** (Visual Studio 2019/2022 recommended on Windows)
*   **OpenGL 3.3+** compatible GPU

## Dependencies
This project uses the following libraries:
1.  **GLFW** (Windowing)
2.  **GLAD** (OpenGL Loader)
3.  **GLM** (Mathematics)

The `CMakeLists.txt` is configured to **automatically download** these dependencies using `FetchContent`. 

## Gameplay
*   **WASD**: Move / turn tank
*   **IJKL**: Aim turret and barrel
*   **SPACE**: Shoot
*   **ENTER**: Start
*   **R**: Restart after game over
*   **Menu**: W/S or 1/2 select, ENTER confirm (on-screen text + highlight bar)
*   **Observe Mode**: WASD move, Q/E up/down, Mouse look, M back to menu, ENTER start, T toggle time (normal/pause)

### Pickups
*   **Green**: Restore health
*   **Yellow**: Speed boost (temporary)
*   **Pink**: Rapid fire (faster shots, lower damage)
*   **Blue**: Shield (temporary damage reduction)

### Core Features
*   Wave-based enemy spawns and scoring
*   Enemy types (sentry, rusher, sniper) with distinct behavior
*   Neon emissive glow + fresnel edge highlight
*   Animated scanline floor grid + HDR/Bloom
*   Directional + spotlight shadow mapping
*   Textured props (procedural + neon-themed PNG textures; PPM fallback)

### How to Build
1.  Open this folder in a terminal.
2.  Run configuration:
    ```bash
    cmake -S . -B build
    ```
    *If this step checks for internet access and fails, you may need to check your network or provide the libraries manually.*
3.  Build the project:
    ```bash
    cmake --build build
    ```
4.  Run the game:
    ```bash
    ./build/Debug/NeonTankArena.exe
    ```

## Troubleshooting
**"Failed to populate/download"**:
If CMake fails to download the libraries (e.g. GitHub timeout), please edit `CMakeLists.txt` to point to your local installation of these libraries if you have them, or check your internet connection.
