#pragma once

#include <SFML/Graphics.hpp>

enum class VegetationType
{
    Oak,
    Birch,
    Pine,
    DarkOak,
    DeadTree,
    CocoaTree,
    Bush,
    Stump
};

class Vegetation
{
public:
    Vegetation(VegetationType type, sf::Vector2f position);

    [[nodiscard]] VegetationType getType() const;
    [[nodiscard]] sf::Vector2f getPosition() const;

private:
    VegetationType type;
    sf::Vector2f position;
    int health{100};
};