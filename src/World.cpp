#include "World.hpp"
#include <random>

World::World(std::uint32_t seed)
    : terrainTexture("assets/tilesets/terrain.png"), terrainGenerator(seed)
{
    terrainTexture.setSmooth(false);
}

void World::draw(sf::RenderWindow& window) const
{
    sf::Sprite sprite(terrainTexture);

    sprite.setScale({
        static_cast<float>(TILE_SCALE),
        static_cast<float>(TILE_SCALE)
    });

    for (const auto& [position, chunk] : chunks)
    {
        for (int y = 0; y < Chunk::SIZE; ++y)
        {
            for (int x = 0; x < Chunk::SIZE; ++x)
            {
                const Tile& tile = chunk.getTile(x, y);

                const int id =
                    static_cast<int>(tile.getType());

                const int textureX =
                    (id % TILESET_COLUMNS) * TILE_SIZE;

                const int textureY =
                    (id / TILESET_COLUMNS) * TILE_SIZE;

                sprite.setTextureRect(
                    sf::IntRect(
                        {textureX, textureY},
                        {TILE_SIZE, TILE_SIZE}
                    )
                );

                const int worldX =
                    position.x * CHUNK_PIXELS
                    + x * TILE_SIZE * TILE_SCALE;

                const int worldY =
                    position.y * CHUNK_PIXELS
                    + y * TILE_SIZE * TILE_SCALE;

                sprite.setPosition({
                    static_cast<float>(worldX),
                    static_cast<float>(worldY)
                });

                window.draw(sprite);
            }
        }
    }
}

void World::update(sf::Vector2f playerPosition)
{
    const int playerChunkX = static_cast<int>(
        std::floor(playerPosition.x / CHUNK_PIXELS)
    );

    const int playerChunkY = static_cast<int>(
        std::floor(playerPosition.y / CHUNK_PIXELS)
    );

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
        const ChunkPosition& position = it->first;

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