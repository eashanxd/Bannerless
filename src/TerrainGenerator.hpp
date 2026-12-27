#pragma once

#include "Tile.hpp"
#include <cstdint>

class TerrainGenerator{
public:
    explicit TerrainGenerator(std::uint32_t seed);

    [[nodiscard]] TileType getTileType(int x, int y) const;

private:
    std::uint32_t seed;

    float randomValue(int x, int y) const;
    float noise(float x, float y) const;
    float lerp(float a, float b, float t) const;
    float smoothStep(float t) const;
};