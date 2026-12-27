#include "Vegetation.hpp"

Vegetation::Vegetation(VegetationType type, sf::Vector2f position)
    : type(type), position(position)
{
}

VegetationType Vegetation::getType() const
{
    return type;
}

sf::Vector2f Vegetation::getPosition() const
{
    return position;
}