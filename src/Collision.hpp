#pragma once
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
