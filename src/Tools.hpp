#pragma once
#include "Loot.hpp"
#include <cmath>
#include "Tile.hpp"
#include <SFML/Graphics.hpp>
#include <string>

namespace Tools {
inline bool equipped(int kind) {
    return kind==Loot::StoneAxe || kind==Loot::StonePickaxe ||
           kind==Loot::StoneSpear || kind==Loot::StoneKnife;
}
inline bool oreHost(TileType t) {
    return t==TileType::CrackedStone || t==TileType::MossyStone;
}
inline bool rock(TileType t) {
    return t==TileType::RockyGrass || t==TileType::RockyDirt || t==TileType::Gravel ||
           oreHost(t);
}
inline bool grant(Loot::Bag& bag,int kind,int qty) {
    auto next=bag;
    while(qty-- > 0) if(!next.add(kind)) return false;
    bag=next;
    return true;
}
struct Strike {
    int kind=Loot::Count;
    float remaining=0;
    sf::Vector2f direction{1,0};
    void start(int tool,sf::Vector2f delta) {
        kind=tool;
        remaining=tool==Loot::StoneSpear?.65f:.38f;
        direction=delta.lengthSquared()>0 ? delta.normalized() : sf::Vector2f{1,0};
    }
    void draw(sf::RenderTarget& out,sf::Vector2f feet) const {
        if(remaining<=0 || kind!=Loot::StoneSpear) return;

        float t=(.65f-remaining)/.3f;
        if(t>=1) return;
        float reach=std::sin(t*3.14159265f);
        auto angle=direction.angle();
        auto hand=feet+sf::Vector2f{0,-20};
        sf::VertexArray mesh(sf::PrimitiveType::Triangles);
        Loot::icon(mesh,kind,{0,0},5.f);
        sf::RenderStates states(&Loot::sheet());
        states.transform.translate(hand+sf::Vector2f{24+52*reach,0}.rotatedBy(angle));
        states.transform.rotate(angle+sf::degrees(45));
        out.draw(mesh,states);
    }
};
}
