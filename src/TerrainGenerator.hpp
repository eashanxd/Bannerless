#pragma once

#include "Tile.hpp"
#include <cstdint>
#include "Vegetation.hpp"
#include <optional>

class TerrainGenerator
{
public:
    explicit TerrainGenerator(std::uint32_t seed);

    [[nodiscard]] TileType getTileType(int x, int y) const;
    [[nodiscard]] std::optional<VegetationType>
    getVegetationType(int x, int y, TileType terrain) const;

private:
    std::optional<VegetationType> candidate(int x, int y, TileType terrain) const;
    std::optional<TileType> pondTile(int x, int y) const;
    std::uint32_t seed;

    float randomValue(int x, int y) const;
    float noise(float x, float y) const;
    float lerp(float a, float b, float t) const;
    float smoothStep(float t) const;
};