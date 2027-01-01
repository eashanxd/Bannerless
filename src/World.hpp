#pragma once

#include <SFML/Graphics.hpp>
#include <unordered_map>
#include <functional>
#include <map>
#include <optional>
#include <random>
#include <cstddef>

#include "Chunk.hpp"
#include "Loot.hpp"
#include "Animal.hpp"
#include "Tiger.hpp"
#include "Construction.hpp"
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
    Tiger tiger;
    Loot::Kind deposit(Building::Cell c) const;
    float depositScale(Building::Cell c) const;
    std::string useTool(int kind,sf::Vector2f cursor,sf::Vector2f feet,Loot::Bag& bag);
    Building::Settlement settlement;
    Construction::Layout layout;
    bool occupied(Building::Cell c,const Player& actor) const;
    const char* siteError(Building::Cell c,const Player& actor,bool floor) const;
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
    std::optional<sf::Vector2f> oakAt(sf::Vector2f cursor, sf::Vector2f feet) const;
    bool oakReady(sf::Vector2f base) const;
    bool hitOak(sf::Vector2f cursor, sf::Vector2f feet);
    void updateApples(float dt);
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
    const sf::Image plantMask = vegetationTexture.copyToImage();
    static constexpr double oakCooldownSeconds = 120.0;
    std::mt19937 oakRng{std::random_device{}()};
    struct OakState { int hitsLeft{}; float shake{}; double cooldown{}; };
    using OakKey = std::pair<int,int>;
    static OakKey oakKey(sf::Vector2f p) { return {int(p.x),int(p.y)}; }
    std::map<OakKey,OakState> oaks;
    struct FallingApple {
        sf::Vector2f start, end;
        float age{};
        static constexpr float fall = 0.52f, bounce = 0.22f;
        sf::Vector2f position() const;
    };
    std::vector<FallingApple> apples;
    sf::Vector2f landingPoint(sf::Vector2f base, sf::Vector2f feet) const;
    void drawApples(sf::RenderWindow& window) const;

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
    // Keep harvest changes separate from deterministic chunk generation.
    struct Harvest { int chops=0, strikes=0; bool cleared=false, mined=false; };
    std::map<Building::Cell,Harvest> harvest;
    void applyHarvest(RenderChunk& chunk,Building::Cell cell,const Harvest& change);
    const Vegetation* plantAt(sf::Vector2f cursor) const;
    TerrainGenerator terrainGenerator;
};
