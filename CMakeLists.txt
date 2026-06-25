cmake_minimum_required(VERSION 3.16)
project(chip8_emu C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED True)

# ---- SDL3 Configuration ----
# Point CMake to the SDL3 development libraries
set(SDL3_PATH "C:/Users/titou/Documents/SDL/x86_64-w64-mingw32")
include_directories(${SDL3_PATH}/include)
link_directories(${SDL3_PATH}/lib)

# ---- Source Files ----
# Gather all .c files from the src/ directory
file(GLOB SOURCES "src/*.c")

# ---- Build ----
add_executable(chip8_emu ${SOURCES})
target_link_libraries(chip8_emu SDL3)

# ---- Auto-copy SDL3.dll to the build directory ----
# On Windows, the .exe needs the .dll in the same folder to run.
# This copies it automatically after each build so you don't have to do it manually.
add_custom_command(TARGET chip8_emu POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL3_PATH}/bin/SDL3.dll"
        $<TARGET_FILE_DIR:chip8_emu>
    COMMENT "Copying SDL3.dll to build directory..."
)
