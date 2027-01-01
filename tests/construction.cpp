#include "../src/Construction.hpp"
#include "../src/Collision.hpp"
#include <cassert>
int main() {
    using namespace Construction;
    sf::Image f("assets/tilesets/floors.png"),w("assets/tilesets/walls.png"),d("assets/tilesets/doors.png");
    assert(f.getSize()==sf::Vector2u(64,32));
    assert(w.getSize()==sf::Vector2u(64,256));
    assert(d.getSize()==sf::Vector2u(64,96));
    Layout s;
    Cell c{-2,0};
    Loot::Bag b;
    assert(!s.place(c,{16},b));
    for(int i=0;i<32;++i) {b.add(Loot::Stick);b.add(Loot::Stone);}
    for(int id=16;id<31;++id) {
        assert(hit(Building::card(id-16).position+sf::Vector2f{1,1})==id);
        assert(s.place(c,{id},b));
        assert(!s.place(c,{id},b));
        assert(s.blocked(c)==(id>=24));
        assert(s.remove(c,b));
    }
    assert(s.place(c,{16},b));
    assert(s.place(c,{24},b));
    for(int bits=0;bits<16;++bits) {
        s.barriers.clear();
        Cell adjacent[]={{-2,-1},{-1,0},{-2,1},{-3,0}};
        for(int k=0;k<4;++k) if(bits&(1<<k)) s.barriers[adjacent[k]]={24};
        assert(s.mask(c)==bits);
        for(int id=24;id<28;++id) {
            auto p=frame({id},bits).position;
            assert(w.getPixel({unsigned(p.x+8),unsigned(p.y+8)}).a==255);
        }
    }
    s.barriers.clear();
    for(int id=28;id<31;++id) for(int dir=0;dir<4;++dir) {
        assert(s.place(c,{id,dir},b));
        assert(s.blocked(c));
        assert(s.mask({-3,0})==(dir%2?0:2));
        for(bool open:{false,true}) {
            s.barriers.at(c).open=open;
            auto p=frame(s.barriers.at(c),0).position;
            assert((d.getPixel({unsigned(p.x+8),unsigned(p.y+8)}).a==0)==open);
            std::vector<sf::FloatRect> obstacles;
            if(s.blocked(c)) obstacles.push_back(Building::bounds(c));
            auto motion=slide({{-130,12},{24,12}},{70,0},obstacles);
            assert((motion.travel.x==70)==open);
        }
        assert(s.remove(c,b) && s.floors.count(c)==1);
    }
    assert(s.remove(c,b));
    assert(Crafting::total(b,Loot::Stick)==30 && Crafting::total(b,Loot::Stone)==32);
}
