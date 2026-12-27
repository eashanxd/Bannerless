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

    // The bush occupies only the bottom portion of its 32x48 sprite.
    [[nodiscard]] bool covers(sf::Vector2f feetInTiles) const {
        if (type != VegetationType::Bush) return false;
        const auto offset = feetInTiles - position;
        const float x = offset.x / 0.70f;
        const float y = (offset.y + 0.68f) / 0.50f;
        return x*x + y*y <= 1.f;
    }

    [[nodiscard]] VegetationType getType() const;
    [[nodiscard]] sf::Vector2f getPosition() const;

private:
    VegetationType type;
    sf::Vector2f position;
    int health{100};
};