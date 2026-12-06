cmake_minimum_required(VERSION 3.25.1)

project(Cascade)

add_library(Cascade STATIC
${CMAKE_CURRENT_SOURCE_DIR}/src/audio.cpp
${CMAKE_CURRENT_SOURCE_DIR}/src/cascade_math.cpp
${CMAKE_CURRENT_SOURCE_DIR}/src/events.cpp
${CMAKE_CURRENT_SOURCE_DIR}/src/game.cpp
${CMAKE_CURRENT_SOURCE_DIR}/src/graphics.cpp
${CMAKE_CURRENT_SOURCE_DIR}/src/keyboard.cpp
${CMAKE_CURRENT_SOURCE_DIR}/src/mouse.cpp
${CMAKE_CURRENT_SOURCE_DIR}/src/physics.cpp
${CMAKE_CURRENT_SOURCE_DIR}/src/scene.cpp
${CMAKE_CURRENT_SOURCE_DIR}/src/ui.cpp)

target_compile_features(Cascade PUBLIC cxx_std_20)

set(SDLTTF_VENDORED ON CACHE BOOL "Use vendored libraries for SDL_ttf")

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/external/SDL)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/external/SDL_ttf)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/external/SDL_image)

target_include_directories(Cascade PUBLIC 
"${CMAKE_CURRENT_SOURCE_DIR}/include"
"${CMAKE_CURRENT_SOURCE_DIR}/external/entt.hpp"
"${CMAKE_CURRENT_SOURCE_DIR}/external/SDL/include"
"${CMAKE_CURRENT_SOURCE_DIR}/external/SDL/include/SDL3"
"${CMAKE_CURRENT_SOURCE_DIR}/external/SDL_ttf/include/SDL3_ttf"
"${CMAKE_CURRENT_SOURCE_DIR}/external/SDL_image/include/SDL3_image")

target_link_libraries(Cascade PUBLIC
SDL3::SDL3
SDL3_ttf::SDL3_ttf
SDL3_image::SDL3_image 
)