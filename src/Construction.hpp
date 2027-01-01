#pragma once
#include "Building.hpp"

namespace Construction {
using Building::Cell;
using Building::center;
inline constexpr int first=16, wall=24, door=28, end=31;
inline constexpr Building::Plan recipes[]={
    {"Oak floor",1,0},{"Walnut floor",2,0},{"Cobblestone",0,1},{"Stone bricks",0,2},
    {"Sandstone",0,2},{"Brick paving",0,2},{"Bamboo floor",1,0},{"Polished stone",0,3},
    {"Log wall",2,0},{"Palisade",3,0},{"Stone wall",0,3},{"Brick wall",1,2},
    {"Wooden door",3,0},{"Reinforced",3,2},{"Iron door",1,5}
};
struct Piece { int id; int facing=0; bool open=false; };
inline const char* needs(int id,const Loot::Bag& bag) {
    const auto& plan=recipes[id-first];
    return Crafting::total(bag,Loot::Stick)<plan.sticks ||
           Crafting::total(bag,Loot::Stone)<plan.stones ? "Need materials" : nullptr;
}
inline sf::IntRect frame(Piece p,int mask) {
    int n=p.id<wall ? p.id-first : p.id<door ? (p.id-wall)*16+mask :
          (p.id-door)*8+p.facing+(p.open?4:0);
    return {{16*(n%4),16*(n/4)},{16,16}};
}
inline void draw(sf::RenderTarget& out,Piece piece,sf::Vector2f pos,int mask=10,
                 sf::Color color=sf::Color::White) {
    static const sf::Texture floors("assets/tilesets/floors.png"),
        walls("assets/tilesets/walls.png"),doors("assets/tilesets/doors.png");
    sf::Sprite s(piece.id<wall?floors:piece.id<door?walls:doors,frame(piece,mask));
    s.setOrigin({8,8});
    s.setScale({3,3});
    s.setPosition(pos);
    s.setColor(color);
    out.draw(s);
}
struct Layout {
    std::map<Cell,Piece> floors, barriers;
    // Bits run clockwise from north. Doors only join along their threshold.
    int mask(Cell c) const {
        constexpr int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
        int bits=0;
        for(int i=0;i<4;++i) {
            auto it=barriers.find({c.first+dx[i],c.second+dy[i]});
            if(it!=barriers.end() && (it->second.id<door || (it->second.facing%2)!=(i%2)))
                bits|=1<<i;
        }
        return bits;
    }
    bool blocked(Cell c) const {
        auto it=barriers.find(c);
        return it!=barriers.end() && !it->second.open;
    }
    bool place(Cell c,Piece piece,Loot::Bag& bag) {
        if(piece.id<first || piece.id>=end || needs(piece.id,bag)) return false;
        auto& layer=piece.id<wall?floors:barriers;
        if(!layer.emplace(c,piece).second) return false;
        const auto& r=recipes[piece.id-first];
        Crafting::consume(bag,Loot::Stick,r.sticks);
        Crafting::consume(bag,Loot::Stone,r.stones);
        return true;
    }
    bool remove(Cell c,Loot::Bag& bag) {
        auto& layer=barriers.count(c)?barriers:floors;
        auto it=layer.find(c);
        if(it==layer.end()) return false;
        auto next=bag;
        const auto& r=recipes[it->second.id-first];
        for(int n=0;n<r.sticks;++n) if(!next.add(Loot::Stick)) return false;
        for(int n=0;n<r.stones;++n) if(!next.add(Loot::Stone)) return false;
        bag=next;
        layer.erase(it);
        return true;
    }
    void render(sf::RenderTarget& out,const sf::FloatRect& view) const {
        auto lo=Building::cell(view.position), hi=Building::cell(view.position+view.size);
        for(int y=lo.second;y<=hi.second;++y) for(int x=lo.first;x<=hi.first;++x) {
            Cell c{x,y};
            auto it=floors.find(c);
            if(it!=floors.end()) draw(out,it->second,center(c));
            it=barriers.find(c);
            if(it!=barriers.end()) draw(out,it->second,center(c),mask(c));
        }
    }
};
inline int hit(sf::Vector2f p) {
    for(int i=first;i<end;++i) if(Building::card(i-first).contains(p)) return i;
    return -1;
}
template<class Box,class Text>
void menu(sf::RenderTarget& out,const Loot::Bag& bag,sf::Vector2f mouse,Box box,Text text) {
    const sf::Color gold{246,193,100},cream{251,237,207},muted{202,181,150};
    text("CONSTRUCTION",178,157,24,gold);
    text("Sticks "+std::to_string(Crafting::total(bag,Loot::Stick))+"    Stones "+
        std::to_string(Crafting::total(bag,Loot::Stone)),490,165,18,cream);
    text("[Esc] Close",857,165,17,muted);
    text("Floors go under walls and doors. Walls connect automatically.",178,199,16,muted);
    int hover=hit(mouse);
    for(int i=first;i<end;++i) {
        auto p=Building::card(i-first).position;
        const auto& r=recipes[i-first];
        auto why=needs(i,bag);
        box(p.x,p.y,204,99,{35,27,24},hover==i?gold:sf::Color{104,76,54});
        draw(out,{i,0,i>=door && hover==i},p+sf::Vector2f{32,48});
        text(r.name,p.x+62,p.y+12,16,cream);
        text(std::to_string(r.sticks)+" sticks  "+std::to_string(r.stones)+" stone",p.x+62,p.y+39,14,muted);
        text(why?why:"Ready",p.x+62,p.y+65,13,why?muted:sf::Color{159,219,145});
    }
    text("Click to place repeatedly. R rotates doors. Right-click ends placement.",178,677,16,cream);
    text("Press E to use a door. Shift + right-click refunds the top layer.",178,710,16,gold);
}
}
