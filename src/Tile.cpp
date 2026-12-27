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
    return true;
}