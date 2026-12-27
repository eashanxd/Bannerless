#include "Chunk.hpp"
#include <stdexcept>

Chunk::Chunk(int chunkX, int chunkY,
             const TerrainGenerator& generator)
    : chunkX(chunkX), chunkY(chunkY)
{
    for (int y = 0; y < SIZE; ++y)
    {
        for (int x = 0; x < SIZE; ++x)
        {
            const int worldX = chunkX * SIZE + x;
            const int worldY = chunkY * SIZE + y;

            const TileType type =
                generator.getTileType(worldX, worldY);

            tiles[y][x] = Tile(type);
        }
    }
}

int Chunk::getChunkX() const {
    return chunkX;
}

int Chunk::getChunkY() const {
    return chunkY;
}

const Tile& Chunk::getTile(int x, int y) const {
    if (x < 0 || x >= SIZE || y < 0 || y >= SIZE) {
        throw std::out_of_range("Tile coordinates out of range");
    }
    return tiles[y][x];
}