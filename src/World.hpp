#pragma once

#include <SFML/Graphics.hpp>
#include <unordered_map>
#include <functional>
#include <cstddef>

#include "Chunk.hpp"
#include "Loot.hpp"
#include "Animal.hpp"
#include "Collision.hpp"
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

class Player;

class World
{
public:
    Loot::Ground loot;
    struct Stats
    {
        std::size_t loaded{};
        std::size_t visible{};
        std::size_t terrainDraws{};
        std::size_t plantDraws{};
        std::size_t rabbits{}, deer{};

        sf::Vector2i tile;
        ChunkPosition chunk;
        TileType terrain{};
    };

    explicit World(std::uint32_t seed);

    void update(sf::Vector2f playerPosition);
    void updateWildlife(float dt, const Player& player);

    TileType terrainAt(sf::Vector2f point) const;
    bool hasBushCover(sf::Vector2f feet) const;
    Motion resolve(sf::FloatRect feet, sf::Vector2f delta) const;
    Stats draw(sf::RenderWindow& window,
           const Player& actor) const;

private:
    static constexpr int TILE_SIZE = 16;
    static constexpr int TILE_SCALE = 3;
    static constexpr int TILESET_COLUMNS = 8;

public:
    static constexpr float TILE_PIXELS = TILE_SIZE * TILE_SCALE;

private:
    static constexpr int RENDER_DISTANCE = 1;

    static constexpr int CHUNK_PIXELS =
        Chunk::SIZE * TILE_SIZE * TILE_SCALE;

    sf::Texture terrainTexture;
    sf::Texture vegetationTexture;
    sf::Texture rabbitTexture{"assets/sprites/rabbit.png"};
    sf::Texture deerTexture{"assets/sprites/deer.png"};
    std::uint32_t worldSeed;

    struct RenderChunk
    {
        Chunk data;
        std::vector<Animal> animals;

        sf::VertexArray mesh{
            sf::PrimitiveType::Triangles};

        RenderChunk(int x, int y,
                    const TerrainGenerator &generator);
    };

    std::unordered_map<ChunkPosition, RenderChunk, ChunkHash> chunks;
    TerrainGenerator terrainGenerator;
};