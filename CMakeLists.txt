cmake_minimum_required(VERSION 3.16)

project(ZombieSurvivalFPS VERSION 1.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

# Prefer the user's local raylib 6.2 checkout; otherwise fetch raylib 6.2.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/raylib-6.2/CMakeLists.txt")
    add_subdirectory(third_party/raylib-6.2 ${CMAKE_BINARY_DIR}/raylib)
else()
    include(FetchContent)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 6.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

add_executable(ZombieSurvivalFPS src/main.cpp)
target_link_libraries(ZombieSurvivalFPS PRIVATE raylib)

if(MSVC)
    target_compile_options(ZombieSurvivalFPS PRIVATE /W4)
else()
    target_compile_options(ZombieSurvivalFPS PRIVATE -Wall -Wextra -Wpedantic)
endif()
