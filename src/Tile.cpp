#include "Tile.hpp"

Tile::Tile(TileType type)
    : type(type)
{
}

TileType Tile::getType() const
{
    return type;
}

bool Tile::isWater() const
{
    return type == TileType::DeepWater || type == TileType::FloatingLeaves;
}