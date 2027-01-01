#pragma once
#include "Furnace.hpp"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <map>
#include <string>

namespace Building {
struct Plan { const char* name; int sticks, stones; bool byHand=false; };
inline constexpr Plan plans[] = {
    {"Crafting table",4,2,true},{"Furnace",2,8},{"Stove",3,6},{"Loom",6,1},
    {"Anvil",3,7},{"Grindstone",4,5},{"Sawmill",7,3},{"Tanning rack",5,1},
    {"Pottery wheel",3,4},{"Spinning wheel",6,2},{"Brewing bench",5,4},{"Mortar",1,4},
    {"Chest",6,2},{"Barrel",5,2},{"Well",6,9},{"Campfire",4,5}
};
using Cell=std::pair<int,int>;
inline Cell cell(sf::Vector2f p) { return {int(std::floor(p.x/48)),int(std::floor(p.y/48))}; }
inline sf::Vector2f center(Cell c) { return {48.f*c.first+24,48.f*c.second+24}; }
inline sf::FloatRect bounds(Cell c) { return {center(c)-sf::Vector2f{24,24},{48,48}}; }
struct Object { int id; bool active=false; Furnace furnace{}; };
inline sf::IntRect frame(Object o) {
    return {{16*(o.id%4),16*(o.id/4)+(o.active?64:0)},{16,16}};
}
inline void draw(sf::RenderTarget& out,Object o,sf::Vector2f p,sf::Color tint=sf::Color::White,float scale=3.f) {
    static const sf::Texture texture("assets/tilesets/placeables.png");
    sf::Sprite sprite(texture,frame(o));
    sprite.setScale({scale,scale});
    sprite.setOrigin({8,8});
    sprite.setPosition(p);
    sprite.setColor(tint);
    out.draw(sprite);
}
struct Settlement {
    std::map<Cell,Object> objects;
    bool tableNear(sf::Vector2f p) const {
        for (const auto& [c,o]:objects)
            if (o.id==0 && (center(c)-p).lengthSquared()<=144*144) return true;
        return false;
    }
    static const char* reason(int id,const Loot::Bag& bag,bool table) {
        if (!plans[id].byHand && !table) return "Need nearby table";
        auto plan=plans[id];
        if (Crafting::total(bag,Loot::Stick)<plan.sticks ||
            Crafting::total(bag,Loot::Stone)<plan.stones) return "Need materials";
        return nullptr;
    }
    bool build(Cell c,int id,Loot::Bag& bag,sf::Vector2f feet) {
        if (id<0 || id>=16 || objects.count(c) || (center(c)-feet).length()>144 ||
            reason(id,bag,tableNear(feet))) return false;
        auto plan=plans[id];
        objects.emplace(c,Object{id});
        Crafting::consume(bag,Loot::Stick,plan.sticks);
        Crafting::consume(bag,Loot::Stone,plan.stones);
        return true;
    }
    bool dismantle(Cell c,Loot::Bag& bag) {
        auto it=objects.find(c);
        if (it==objects.end() || !it->second.furnace.empty()) return false;
        auto plan=plans[it->second.id];
        auto next=bag;
        for (int i=0;i<plan.sticks;++i) if (!next.add(Loot::Stick)) return false;
        for (int i=0;i<plan.stones;++i) if (!next.add(Loot::Stone)) return false;
        bag=next;
        objects.erase(it);
        return true;
    }
};
inline sf::FloatRect card(int id) { return {{171.f+213*(id%4),228.f+109*(id/4)},{204,99}}; }
inline int hit(sf::Vector2f mouse,bool table) {
    int slot=0;
    for (int i=0;i<16;++i) {
        if (plans[i].byHand==table) continue;
        if (card(slot++).contains(mouse)) return i;
    }
    return -1;
}
template<class Box,class Text>
void menu(sf::RenderTarget& out,const Loot::Bag& bag,bool table,sf::Vector2f mouse,Box box,Text text) {
    const sf::Color gold{246,193,100},cream{251,237,207},muted{202,181,150},green{159,219,145};
    text(table?"CRAFTING TABLE":"HAND CRAFTING",178,157,24,gold);
    text("Sticks "+std::to_string(Crafting::total(bag,Loot::Stick))+"    Stones "+
        std::to_string(Crafting::total(bag,Loot::Stone)),490,165,18,cream);
    text("[B / Esc] Close",839,165,17,muted);
    int slot=0;
    const int hovered=hit(mouse,table);
    text(table?"Stay within three tiles of a table while placing your build.":"Place a table and press E to craft more items.",178,199,16,muted);
    for (int i=0;i<16;++i) {
        if (plans[i].byHand==table) continue;
        auto p=card(slot++).position;
        auto plan=plans[i];
        auto why=Settlement::reason(i,bag,table);
        box(p.x,p.y,204,99,{35,27,24},hovered==i?gold:sf::Color{104,76,54});
        draw(out,{i,hovered==i},p+sf::Vector2f{32,48});
        text(plan.name,p.x+62,p.y+12,16,cream);
        text(std::to_string(plan.sticks)+" sticks  "+std::to_string(plan.stones)+" stone",p.x+62,p.y+39,14,muted);
        text(why?why:"Ready",p.x+62,p.y+65,13,why?muted:green);
    }
    text("Select a plan, then left-click a green tile. Right-click cancels.",178,677,17,cream);
    text("Press E at a table to craft. Shift + right-click dismantles and refunds materials.",178,710,16,gold);
}
}
