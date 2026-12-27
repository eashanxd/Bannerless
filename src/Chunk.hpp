#pragma once
#include "Tile.hpp"
#include <array>
#include "TerrainGenerator.hpp"
#include "Vegetation.hpp"
#include <vector>

class Chunk
{
public:
    static constexpr int SIZE = 16;
    Chunk(int chunkX, int chunkY,
          const TerrainGenerator &generator);
    [[nodiscard]] int getChunkX() const;
    [[nodiscard]] int getChunkY() const;

    [[nodiscard]] const Tile &getTile(int x, int y) const;
    [[nodiscard]] const std::vector<Vegetation>&
    getVegetation() const;

private:
    std::vector<Vegetation> vegetation;
    int chunkX;
    int chunkY;
    std::array<std::array<Tile, SIZE>, SIZE> tiles;
};