#pragma once

#include <SFML/Graphics.hpp>
#include <unordered_map>
#include <functional>
#include <cstddef>

#include "Chunk.hpp"
#include "TerrainGenerator.hpp"

struct ChunkPosition
{
    int x;
    int y;

    bool operator==(const ChunkPosition &other) const
    {
        return x == other.x && y == other.y;
    }
};

struct ChunkHash
{
    std::size_t operator()(const ChunkPosition &pos) const
    {
        std::size_t h1 = std::hash<int>{}(pos.x);
        std::size_t h2 = std::hash<int>{}(pos.y);

        return h1 ^ (h2 + 0x9e3779b9u + (h1 << 6) + (h1 >> 2));
    }
};

class World
{
public:
    explicit World(std::uint32_t seed);

    void update(sf::Vector2f playerPosition);

    void draw(sf::RenderWindow &window) const;

private:
    static constexpr int TILE_SIZE = 16;
    static constexpr int TILE_SCALE = 3;
    static constexpr int TILESET_COLUMNS = 8;

    static constexpr int RENDER_DISTANCE = 1;

    static constexpr int CHUNK_PIXELS =
        Chunk::SIZE * TILE_SIZE * TILE_SCALE;

    sf::Texture terrainTexture;

    struct RenderChunk
    {
        Chunk data;

        sf::VertexArray mesh{
            sf::PrimitiveType::Triangles};

        RenderChunk(int x, int y,
                    const TerrainGenerator &generator);
    };

    std::unordered_map<ChunkPosition, RenderChunk, ChunkHash> chunks;
    TerrainGenerator terrainGenerator;
};