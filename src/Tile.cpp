#include "Tile.hpp"

Tile::Tile(TileType type)
    : type(type)
{
}

TileType Tile::getType() const
{
    return type;
}

bool Tile::isWalkable() const
{
    return type != TileType::DeepWater && type != TileType::LilyPad &&
           type != TileType::FloatingLeaves;
}