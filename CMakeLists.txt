# Minimum CMake version that has good C++20 modules support
cmake_minimum_required(VERSION 4.1.2)
project(VulkanRenderer LANGUAGES CXX)

add_library(VulkanRenderer STATIC libs/stb_image.h)

# Add all your module interface/partition units
target_sources(VulkanRenderer
        PUBLIC
        FILE_SET CXX_MODULES FILES
        src/graphics_functions.ixx
        src/graphics_types.ixx
        src/graphics_core.ixx
        src/graphics_init.ixx
        src/graphics_font.ixx
        src/graphics_text.ixx
        src/graphics_renderer.ixx
)

include(FetchContent)

# -------------------------
# SDL3
# -------------------------
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(VENDORED_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendored")


# We use FetchContent to populate the vendored directory if empty.
FetchContent_Declare(
        SDL
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.0
        SOURCE_DIR ${VENDORED_DIR}/SDL
)
FetchContent_MakeAvailable(SDL)

# Force find_package(SDL3) to use FetchContent-built SDL
set(SDL3_DIR
        ${CMAKE_BINARY_DIR}/_deps/sdl-build
        CACHE PATH "Path to FetchContent SDL3Config.cmake" FORCE
)


# Important for modules: tell consumers where to find the .ixx files
target_include_directories(VulkanRenderer PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        # $<INSTALL_INTERFACE:include>   ← add later if you install()
)


set_target_properties(VulkanRenderer PROPERTIES CXX_SCAN_FOR_MODULES ON)

# Dependencies (PUBLIC = propagated to users)
find_package(Vulkan REQUIRED)
target_link_libraries(VulkanRenderer
        PUBLIC
        SDL3::SDL3
        Vulkan::Vulkan
)

# Optional but nice: enforce C++20 (or 23) everywhere
target_compile_features(VulkanRenderer PUBLIC cxx_std_23)   # or cxx_std_23

# Usually not needed anymore
set_target_properties(VulkanRenderer PROPERTIES LINKER_LANGUAGE CXX)
