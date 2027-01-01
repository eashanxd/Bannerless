#pragma once
#include "Vegetation.hpp"
#include "Tile.hpp"

namespace Placement {
inline bool dry(TileType tile) {
    return !Tile(tile).isWater() && tile!=TileType::LilyPad;
}

// Movement and construction share the same trunk footprint.
inline sf::FloatRect trunk(VegetationType type,sf::Vector2f base,float scale) {
    // Width, height and bottom padding in source sprite pixels.
    float w = 8, h = 5, pad = 0;
    switch (type) {
        case VegetationType::Bush: return {};
        case VegetationType::Birch: w = 4; pad = 3; break;
        case VegetationType::Pine: w = 7; pad = 1; break;
        case VegetationType::DarkOak: w = 10; pad = 1; break;
        case VegetationType::DeadTree: w = 6; pad = 5; break;
        case VegetationType::CocoaTree: pad = 3; break;
        case VegetationType::Stump: pad = 2; break;
        case VegetationType::Oak: break;
    }

    return {base-sf::Vector2f{w/2,h+pad}*scale,sf::Vector2f{w,h}*scale};
}

inline bool obstructs(const Vegetation& plant,sf::FloatRect area,float tileSize) {
    auto base=plant.getPosition()*tileSize;
    if (plant.getType()==VegetationType::Bush)
        return area.contains(base) || plant.covers(area.getCenter()/tileSize);
    return area.findIntersection(trunk(plant.getType(),base,tileSize/16.f)).has_value();
}
}
