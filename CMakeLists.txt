cmake_minimum_required(VERSION 3.28)

project(MyGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(BUILD_SHARED_LIBS OFF)
set(SFML_BUILD_AUDIO OFF)
set(SFML_BUILD_NETWORK OFF)

FetchContent_Declare(
    SFML
    URL https://github.com/SFML/SFML/archive/refs/tags/3.1.0.zip
)

FetchContent_MakeAvailable(SFML)

add_executable(MyGame
    src/main.cpp
    src/DayNightCycle.cpp
    src/player.cpp
    src/Tile.cpp
    src/World.cpp
    src/Chunk.cpp
    src/TerrainGenerator.cpp
    src/Vegetation.cpp
    src/Animal.cpp
    src/Tiger.cpp
)

target_link_libraries(MyGame PRIVATE SFML::Graphics)