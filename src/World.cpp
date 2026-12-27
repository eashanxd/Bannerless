#include "World.hpp"
#include <random>
#include <cmath>

World::World(std::uint32_t seed)
    : terrainTexture("assets/tilesets/terrain.png"),
      vegetationTexture("assets/tilesets/vegetation.png"),
      terrainGenerator(seed)
{
    terrainTexture.setSmooth(false);
    vegetationTexture.setSmooth(false);
}

World::RenderChunk::RenderChunk(
    int x,
    int y,
    const TerrainGenerator &generator)
    : data(x, y, generator)
{
    constexpr float s = TILE_SIZE * TILE_SCALE;
    constexpr float t = TILE_SIZE;

    mesh.resize(Chunk::SIZE * Chunk::SIZE * 6);

    for (int j = 0; j < Chunk::SIZE; ++j)
    {
        for (int i = 0; i < Chunk::SIZE; ++i)
        {
            const int id =
                static_cast<int>(data.getTile(i, j).getType());

            // Texture coordinates
            const float u = (id % TILESET_COLUMNS) * t;
            const float v = (id / TILESET_COLUMNS) * t;

            // World coordinates
            const float left = (x * Chunk::SIZE + i) * s;
            const float top = (y * Chunk::SIZE + j) * s;

            // Starting vertex index
            const auto k = 6 * (j * Chunk::SIZE + i);

            // First triangle
            mesh[k] = {
                {left, top},
                sf::Color::White,
                {u, v}};

            mesh[k + 1] = {
                {left + s, top},
                sf::Color::White,
                {u + t, v}};

            mesh[k + 2] = {
                {left, top + s},
                sf::Color::White,
                {u, v + t}};

            // Second triangle
            mesh[k + 3] = mesh[k + 2];
            mesh[k + 4] = mesh[k + 1];

            mesh[k + 5] = {
                {left + s, top + s},
                sf::Color::White,
                {u + t, v + t}};
        }
    }
}

World::Stats World::draw(sf::RenderWindow &window,
                         sf::Vector2f player) const
{
    Stats stats{};

    stats.loaded = chunks.size();

    constexpr float pixels = TILE_SIZE * TILE_SCALE;

    stats.tile = {
        static_cast<int>(std::floor(player.x / pixels)),
        static_cast<int>(std::floor(player.y / pixels))};

    stats.chunk = {
        static_cast<int>(std::floor(player.x / CHUNK_PIXELS)),
        static_cast<int>(std::floor(player.y / CHUNK_PIXELS))};

    const auto &data = chunks.at(stats.chunk).data;

    const int localX =
        stats.tile.x - stats.chunk.x * Chunk::SIZE;

    const int localY =
        stats.tile.y - stats.chunk.y * Chunk::SIZE;

    stats.terrain = data.getTile(localX, localY).getType();

    const auto &view = window.getView();

    const sf::FloatRect visible(
        view.getCenter() - view.getSize() / 2.f,
        view.getSize());

    sf::RenderStates states;
    states.texture = &terrainTexture;

    constexpr float size = CHUNK_PIXELS;

    for (const auto &[pos, chunk] : chunks)
    {
        const sf::FloatRect bounds(
            {pos.x * size, pos.y * size},
            {size, size});

        if (visible.findIntersection(bounds))
        {
            ++stats.visible;

            window.draw(chunk.mesh, states);

            ++stats.draws;
        }
    }

    sf::Sprite sprite(vegetationTexture);

    constexpr int WIDTH = 32;
    constexpr int HEIGHT = 48;
    constexpr int COLUMNS = 4;

    sprite.setScale({3.f, 3.f});
    sprite.setOrigin({16.f, 48.f});

    for (const auto &[pos, chunk] : chunks)
    {
        for (const auto &plant : chunk.data.getVegetation())
        {
            const int id =
                static_cast<int>(plant.getType());

            const int textureX = (id % COLUMNS) * WIDTH;
            const int textureY = (id / COLUMNS) * HEIGHT;

            sprite.setTextureRect(
                sf::IntRect(
                    {textureX, textureY},
                    {WIDTH, HEIGHT}));

            sprite.setPosition(
                plant.getPosition() * pixels);

            if (visible.findIntersection(sprite.getGlobalBounds()))
            {
                window.draw(sprite);
                ++stats.draws;
            }
        }
    }

    return stats;
}

void World::update(sf::Vector2f playerPosition)
{
    const int playerChunkX = static_cast<int>(
        std::floor(playerPosition.x / CHUNK_PIXELS));

    const int playerChunkY = static_cast<int>(
        std::floor(playerPosition.y / CHUNK_PIXELS));

    for (int y = playerChunkY - RENDER_DISTANCE;
         y <= playerChunkY + RENDER_DISTANCE; ++y)
    {
        for (int x = playerChunkX - RENDER_DISTANCE;
             x <= playerChunkX + RENDER_DISTANCE; ++x)
        {
            ChunkPosition position{x, y};

            chunks.try_emplace(position, x, y, terrainGenerator);
        }
    }

    // Unload distant chunks
    for (auto it = chunks.begin(); it != chunks.end();)
    {
        const ChunkPosition &position = it->first;

        if (std::abs(position.x - playerChunkX) > RENDER_DISTANCE ||
            std::abs(position.y - playerChunkY) > RENDER_DISTANCE)
        {
            it = chunks.erase(it);
        }
        else
        {
            ++it;
        }
    }
}