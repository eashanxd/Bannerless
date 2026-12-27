#pragma once
#include "Tile.hpp"
#include <array>
#include "TerrainGenerator.hpp"

class Chunk{
public:
    static constexpr int SIZE = 16;
    Chunk(int chunkX, int chunkY,
      const TerrainGenerator& generator);
    [[nodiscard]] int getChunkX() const;
    [[nodiscard]] int getChunkY() const;

    [[nodiscard]] const Tile&  getTile(int x, int y) const;
private:
    int chunkX;
    int chunkY;
    std::array<std::array<Tile, SIZE>, SIZE> tiles;
};