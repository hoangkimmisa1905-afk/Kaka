cmake_minimum_required(VERSION 3.25)

project(ZonoAutoPilot VERSION 0.1.1)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
)

setup_geode_mod(${PROJECT_NAME})
