#include "World.hpp"
#include "Player.hpp"
#include <algorithm>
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
                         const Player& actor) const
{
    const auto player = actor.getPosition();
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

            ++stats.terrainDraws;
        }
    }

    sf::Sprite sprite(vegetationTexture);

    constexpr int WIDTH = 32;
    constexpr int HEIGHT = 48;
    constexpr int COLUMNS = 4;

    sprite.setScale({float(TILE_SCALE), float(TILE_SCALE)});
    std::vector<const Vegetation*> plants;
    sprite.setOrigin({16.f, 48.f});

    for (const auto &[pos, chunk] : chunks)
    {
        for (const auto &plant : chunk.data.getVegetation())
        {
            sprite.setTextureRect({{0, 0}, {WIDTH, HEIGHT}});
            sprite.setPosition(plant.getPosition() * pixels);
            if (visible.findIntersection(sprite.getGlobalBounds()))
                plants.push_back(&plant);
        }
    }

    std::sort(plants.begin(), plants.end(), [](const auto* a, const auto* b) {
        const auto p = a->getPosition(), q = b->getPosition();
        return p.y == q.y ? p.x < q.x : p.y < q.y;
    });

    // Insert the player at the correct depth, drawing it exactly once.
    bool drawn = false;
    for (const auto* plant : plants)
    {
        const auto base = plant->getPosition() * pixels;
        if (!drawn && actor.feetY() < base.y)
        {
            actor.draw(window);
            drawn = true;
        }
        const int id = static_cast<int>(plant->getType());
        sprite.setTextureRect({{(id % COLUMNS) * WIDTH, (id / COLUMNS) * HEIGHT},
                               {WIDTH, HEIGHT}});
        sprite.setPosition(base);
        window.draw(sprite);
        ++stats.plantDraws;
    }
    if (!drawn) actor.draw(window);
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

bool World::hasBushCover(sf::Vector2f feet) const
{
    const auto point = feet / TILE_PIXELS;
    // A bush can extend into the next chunk.
    for (const auto& entry : chunks)
        for (const auto& plant : entry.second.data.getVegetation())
            if (plant.covers(point)) return true;
    return false;
}

Motion World::resolve(sf::FloatRect feet, sf::Vector2f delta) const
{
    std::vector<sf::FloatRect> nearby;
    // Sweep only the tiles touched by this step, including diagonal movement.
    const auto tileIndex = [](float p) {
        return static_cast<int>(std::floor(p / TILE_PIXELS));
    };
    const auto start = feet.position;
    const auto end = start + delta;
    const int right = tileIndex(std::max(start.x, end.x) + feet.size.x);
    const int bottom = tileIndex(std::max(start.y, end.y) + feet.size.y);
    for (int y = tileIndex(std::min(start.y, end.y)); y <= bottom; ++y) {
        for (int x = tileIndex(std::min(start.x, end.x)); x <= right; ++x) {
            const int lx = (x % Chunk::SIZE + Chunk::SIZE) % Chunk::SIZE;
            const int ly = (y % Chunk::SIZE + Chunk::SIZE) % Chunk::SIZE;
            const auto chunk = chunks.find({(x-lx)/Chunk::SIZE, (y-ly)/Chunk::SIZE});
            if (chunk != chunks.end() && !chunk->second.data.getTile(lx, ly).isWalkable())
                nearby.emplace_back(sf::Vector2f{x*TILE_PIXELS, y*TILE_PIXELS},
                                    sf::Vector2f{TILE_PIXELS, TILE_PIXELS});
        }
    }
    for (const auto& item : chunks) {
        for (const auto& plant : item.second.data.getVegetation()) {
            // Width, height and bottom padding in source sprite pixels.
            float w = 8, h = 5, pad = 0;
            switch (plant.getType()) {
                case VegetationType::Bush: continue;
                case VegetationType::Birch: w = 4; pad = 3; break;
                case VegetationType::Pine: w = 7; pad = 1; break;
                case VegetationType::DarkOak: w = 10; pad = 1; break;
                case VegetationType::DeadTree: w = 6; pad = 5; break;
                case VegetationType::CocoaTree: pad = 3; break;
                case VegetationType::Stump: pad = 2; break;
                case VegetationType::Oak: break;
            }
            const auto base = plant.getPosition() * TILE_PIXELS;
            if (std::abs(base.x - feet.position.x) > 64 + std::abs(delta.x) ||
                std::abs(base.y - feet.position.y) > 64 + std::abs(delta.y)) continue;
            nearby.emplace_back(base - sf::Vector2f{w/2, h+pad} * float(TILE_SCALE),
                                sf::Vector2f{w,h} * float(TILE_SCALE));
        }
    }
    return slide(feet, delta, nearby);
}