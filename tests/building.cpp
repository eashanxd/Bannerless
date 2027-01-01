#include "../src/Building.hpp"
#include <cassert>
int main() {
    using namespace Building;
    sf::Image sheet("assets/tilesets/placeables.png");
    assert(sheet.getSize()==sf::Vector2u(64,128));
    assert(cell({-1,-49})==Cell(-1,-2));
    Loot::Bag bag;
    for(int n=0;n<32;++n) {bag.add(Loot::Stick);bag.add(Loot::Stone);}
    Settlement s;
    const sf::Vector2f feet{24,24};
    assert(hit(card(1).position+sf::Vector2f{10,10},false)==-1);
    assert(hit(card(15).position+sf::Vector2f{10,10},true)==-1);
    for(int i=1;i<16;++i) assert(!s.build({1,0},i,bag,feet));
    assert(!s.build({4,0},0,bag,feet));
    assert(s.build({1,0},0,bag,feet));
    assert(!s.build({1,0},0,bag,feet));
    for(int i=0;i<16;++i) {
        assert(hit(card(i==0?0:i-1).position+sf::Vector2f{10,10},i!=0)==i);
        auto p=frame({i}).position,q=frame({i,true}).position;
        assert(q.y==p.y+64);
        int changed=0;
        for(int y=0;y<16;++y) for(int x=0;x<16;++x) {
            auto a=sheet.getPixel({unsigned(p.x+x),unsigned(p.y+y)});
            auto b=sheet.getPixel({unsigned(q.x+x),unsigned(q.y+y)});
            if(y>=14) assert(a==b);
            changed+=a!=b;
        }
        assert(changed>0);
        assert(s.build({0,1},i,bag,feet));
        assert(s.dismantle({0,1},bag));
    }
    Loot::Bag full;
    for(auto& slot:full.slots) slot={Loot::Apple,16};
    assert(!s.dismantle({1,0},full));
    assert(s.dismantle({1,0},bag));
    assert(Crafting::total(bag,Loot::Stick)==32 && Crafting::total(bag,Loot::Stone)==32);
}
