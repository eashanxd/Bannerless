#pragma once
#include "Tile.hpp"
#include <SFML/Graphics/Rect.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

struct Motion {
    sf::Vector2f travel{};
    // Outward normals of contacted faces. A corner can block both axes.
    sf::Vector2f normal{};
};

inline Motion slide(sf::FloatRect feet, sf::Vector2f delta,
                    const std::vector<sf::FloatRect>& trunks)
{
    Motion result;
    // A collision removes one axis, so at most two sweeps are needed.
    for (int pass = 0; pass < 2 && delta.lengthSquared() > 0; ++pass) {
        float first = 1.f;
        sf::Vector2f hit{};
        for (const auto& trunk : trunks) {
            // Expand the trunk so we can sweep the top-left point of the feet.
            const auto lo = trunk.position - feet.size;
            const auto hi = trunk.position + trunk.size;
            const auto p = feet.position;
            const float inf = std::numeric_limits<float>::infinity();
            auto interval = [inf](float pos, float step, float a, float b) {
                if (step == 0)
                    return pos > a && pos < b ? sf::Vector2f{-inf,inf}
                                               : sf::Vector2f{inf,-inf};
                const float u = (a-pos)/step, v = (b-pos)/step;
                return sf::Vector2f{std::min(u,v),std::max(u,v)};
            };
            const auto x = interval(p.x,delta.x,lo.x,hi.x);
            const auto y = interval(p.y,delta.y,lo.y,hi.y);
            const float entry = std::max(x.x,y.x);
            if (entry < 0 || entry > first || entry >= std::min(x.y,y.y)) continue;
            if (entry < first) hit = {};
            first = entry;
            if (x.x == entry) hit.x = delta.x > 0 ? -1.f : 1.f;
            if (y.x == entry) hit.y = delta.y > 0 ? -1.f : 1.f;
        }
        auto move = delta * first;
        // Tiny gap keeps roundoff from putting the feet inside the trunk.
        if (hit.x) move.x -= std::copysign(std::min(0.01f,std::abs(move.x)),move.x);
        if (hit.y) move.y -= std::copysign(std::min(0.01f,std::abs(move.y)),move.y);
        feet.position += move;
        result.travel += move;
        result.normal += hit;
        delta *= 1.f - first;
        if (hit.x) delta.x = 0;
        if (hit.y) delta.y = 0;
    }
    return result;
}

// The fastest frame travels 36 px, less than one 48 px tile per axis.
// Test the two possible boundary crossings in order, even on diagonals.
template<class Lookup>
void blockWaterToPad(Motion& motion, sf::Vector2f start, float size, Lookup terrain)
{
    const auto end = start + motion.travel;
    auto crossing = [size](float from, float to) {
        const float a = std::floor(from / size), b = std::floor(to / size);
        if (a == b) return 2.f;
        return (std::max(a, b) * size - from) / (to - from);
    };
    const float tx = crossing(start.x, end.x);
    const float ty = crossing(start.y, end.y);
    if (tx > 1 && ty > 1) return;
    auto point = start;
    auto step = [&](bool horizontal, float t) {
        if (t > 1) return;
        auto next = point;
        if (horizontal) next.x = end.x;
        else next.y = end.y;
        if (Tile(terrain(point)).isWater() && terrain(next) == TileType::LilyPad) {
            float& travel = horizontal ? motion.travel.x : motion.travel.y;
            float& normal = horizontal ? motion.normal.x : motion.normal.y;
            normal = travel > 0 ? -1.f : 1.f;
            travel = std::copysign(std::max(0.f, std::abs(travel) * t - 0.01f), travel);
        } else {
            point = next;
        }
    };
    if (tx == ty) {
        // An exact corner crossing has no intervening tile.
        if (Tile(terrain(start)).isWater() && terrain(end) == TileType::LilyPad) {
            motion.travel *= std::max(0.f, tx - 0.001f);
            motion.normal = {end.x > start.x ? -1.f : 1.f, end.y > start.y ? -1.f : 1.f};
        }
        return;
    }
    step(tx < ty, std::min(tx, ty));
    step(tx > ty, std::max(tx, ty));
}
