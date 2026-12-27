#include "TerrainGenerator.hpp"
#include <cmath>

TerrainGenerator::TerrainGenerator(std::uint32_t seed)
    : seed(seed)
{
}

float TerrainGenerator::lerp(float a, float b, float t) const
{
    return a + t * (b - a);
}

float TerrainGenerator::smoothStep(float t) const
{
    return ((t * t) * (3 - 2 * t));
}

float TerrainGenerator::randomValue(int x, int y) const
{
    std::uint32_t hash = seed;

    hash ^= static_cast<std::uint32_t>(x) * 374761393u;
    hash ^= static_cast<std::uint32_t>(y) * 668265263u;

    hash = (hash ^ (hash >> 13)) * 1274126177u;
    hash ^= hash >> 16;

    return static_cast<float>(hash) / 4294967295.f;
}

float TerrainGenerator::noise(float x, float y) const
{
    // Find the surrounding grid coordinates
    const int x0 = static_cast<int>(std::floor(x));
    const int y0 = static_cast<int>(std::floor(y));

    const int x1 = x0 + 1;
    const int y1 = y0 + 1;

    // Calculate fractional positions
    const float sx = smoothStep(x - x0);
    const float sy = smoothStep(y - y0);

    // Generate values at all four corners
    const float topLeft = randomValue(x0, y0);
    const float topRight = randomValue(x1, y0);
    const float bottomLeft = randomValue(x0, y1);
    const float bottomRight = randomValue(x1, y1);

    // Horizontal interpolation
    const float top = lerp(topLeft, topRight, sx);
    const float bottom = lerp(bottomLeft, bottomRight, sx);

    // Vertical interpolation
    return lerp(top, bottom, sy);
}

// Use world coordinates so ponds can cross chunk boundaries. Each 24-tile
// cell leaves room for the whole pond, including a one-tile sandy bank.
std::optional<TileType> TerrainGenerator::pondTile(int x, int y) const
{
    const int cx = static_cast<int>(std::floor((x - 4.0) / 24.0));
    const int cy = static_cast<int>(std::floor(y / 24.0));
    const bool starter = cx == 0 && cy == 0;
    if (!starter && randomValue(cx + 3100, cy) > 0.55f)
        return std::nullopt;

    const int centerX = starter ? 16 : cx * 24 + 13 + int(6 * randomValue(cx + 3200, cy));
    const int centerY = starter ? 10 : cy * 24 + 9 + int(6 * randomValue(cx + 3300, cy));
    if (std::abs(x - centerX) > 7 || std::abs(y - centerY) > 7)
        return std::nullopt;

    const float rx = 3.5f + 2.f * randomValue(cx + 3400, cy);
    const float ry = 2.8f + 2.f * randomValue(cx + 3500, cy);
    const auto wet = [&](int u, int v) {
        const float dx = (u - centerX) / rx;
        const float dy = (v - centerY) / ry;
        const float ripple = noise(u * 0.37f + 400.f, v * 0.37f) - 0.5f;
        return dx*dx + dy*dy < 1.f + 0.5f * ripple;
    };
    const bool inside = wet(x, y);
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            if ((dx || dy) && wet(x + dx, y + dy) != inside)
                return inside ? TileType::ShallowWater : TileType::Sand;

    if (!inside) return std::nullopt;
    const float detail = randomValue(x + 3600, y);
    if (detail < 0.08f) return TileType::LilyPad;
    if (detail < 0.14f) return TileType::FloatingLeaves;
    return TileType::DeepWater;
}

TileType TerrainGenerator::getTileType(int x, int y) const
{
    if (const auto pond = pondTile(x, y)) return *pond;

    const float elevation = noise(x * 0.05f, y * 0.05f);

    const float moisture = noise(
        x * 0.04f + 500.f,
        y * 0.04f + 500.f
    );

    const float decoration = randomValue(x, y);

    // Sandy regions
    if (elevation < 0.15f)
        return TileType::Sand;

    // Lowlands
    if (elevation < 0.30f)
    {
        if (moisture > 0.65f)
            return TileType::Mud;

        return TileType::Dirt;
    }

    // Mountains
    if (elevation > 0.80f)
    {
        if (moisture > 0.60f)
            return TileType::MossyStone;

        return TileType::CrackedStone;
    }

    // Rocky regions
    if (elevation > 0.70f)
    {
        if (decoration < 0.35f)
            return TileType::Gravel;

        return TileType::RockyDirt;
    }

    // Forests
    if (moisture > 0.65f)
    {
        if (decoration < 0.15f)
            return TileType::Moss;

        return TileType::ForestGrass;
    }

    // Grassland variations
    if (decoration < 0.05f)
        return TileType::Flowers;

    if (decoration < 0.09f)
        return TileType::PurpleFlowers;

    if (decoration < 0.15f)
        return TileType::FallenLeaves;

    if (decoration < 0.20f)
        return TileType::RockyGrass;

    if (decoration < 0.25f)
        return TileType::DryGrass;

    return TileType::Grass;
}

std::optional<VegetationType>
TerrainGenerator::candidate(
    int x, int y, TileType terrain) const
{
    const float chance = randomValue(x + 10000, y + 10000);
    const float variety = randomValue(x + 20000, y + 20000);

    switch (terrain)
    {
        case TileType::Grass:
            if (chance < 0.03f)
            {
                if (variety < 0.7f)
                    return VegetationType::Oak;

                return VegetationType::Birch;
            }
            break;

        case TileType::ForestGrass:
            if (chance < 0.15f)
            {
                if (variety < 0.4f)
                    return VegetationType::Oak;

                if (variety < 0.7f)
                    return VegetationType::Pine;

                return VegetationType::DarkOak;
            }
            break;

        case TileType::Moss:
            if (chance < 0.08f)
            {
                if (variety < 0.3f)
                    return VegetationType::CocoaTree;

                return VegetationType::DarkOak;
            }
            break;

        case TileType::DryGrass:
        case TileType::Mud:
            if (chance < 0.03f)
                return VegetationType::DeadTree;
            break;

        case TileType::Flowers:
        case TileType::PurpleFlowers:
            if (chance < 0.10f)
                return VegetationType::Bush;
            break;

        default:
            break;
    }

    return std::nullopt;
}

// Compare original candidates, never already-loaded neighbours.
// Lower chance wins. Coordinates break ties across chunk edges.
std::optional<VegetationType> TerrainGenerator::getVegetationType(
    int x, int y, TileType terrain) const
{
    const auto plant = candidate(x, y, terrain);
    if (!plant) return std::nullopt;

    const float rank = randomValue(x + 10000, y + 10000);
    for (int dy = -1; dy <= 1; ++dy)
    {
        for (int dx = -1; dx <= 1; ++dx)
        {
            if (!dx && !dy) continue;
            const int nx = x + dx, ny = y + dy;
            const float other = randomValue(nx + 10000, ny + 10000);
            const bool earlier = dy < 0 || (dy == 0 && dx < 0);
            if ((other < rank || (other == rank && earlier)) &&
                candidate(nx, ny, getTileType(nx, ny)))
                return std::nullopt;
        }
    }
    return plant;
}
