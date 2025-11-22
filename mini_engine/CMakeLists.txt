cmake_minimum_required(VERSION 3.20)
project(MiniEngine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SFML 3: components are capitalized; vcpkg gives CONFIG packages
find_package(SFML CONFIG REQUIRED COMPONENTS Graphics Window System)
find_package(ImGui-SFML CONFIG REQUIRED)

add_executable(mini_engine
    src/main.cpp
)

target_link_libraries(mini_engine PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
    ImGui-SFML::ImGui-SFML
)
