cmake_minimum_required(VERSION 3.25)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(ZonoAutoPilot VERSION 0.1.2)

# Collect the mod's C++ source files.
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)

# Create the native mod library.
add_library(${PROJECT_NAME} SHARED ${SOURCES})

# The Geode build action sets GEODE_SDK to the SDK directory.
if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK to point to the Geode SDK directory.")
endif()

message(STATUS "Found Geode SDK: $ENV{GEODE_SDK}")

# IMPORTANT: Load Geode's CMake files before calling setup_geode_mod.
add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

# Link the target with Geode and package the .geode mod.
setup_geode_mod(${PROJECT_NAME})
