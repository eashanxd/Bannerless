#include "../src/Tools.hpp"
#include "../src/World.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace Loot;
    for(auto recipe:Crafting::recipes) {
        Bag b;
        assert(Crafting::craft(b,recipe)==Crafting::Status::Missing);
        for(int i=0;i<recipe.sticks;++i) b.add(Stick);
        for(int i=0;i<recipe.stones;++i) b.add(Stone);
        assert(Crafting::craft(b,recipe)==Crafting::Status::Ready);
        assert(Tools::equipped(b.slots[0].kind));
    }
    Bag full;
    for(auto& s:full.slots) s={Stick,64};
    full.slots[1].qty=63;
    assert(!Tools::grant(full,Stick,4) && full.slots[1].qty==63);
    World w(42);
    w.update({0,0});
    Bag b;
    b.slots[0]={StonePickaxe,1};
    bool rock=false,tree=false,bush=false;
    sf::Vector2f mined,felled,cut;
    TerrainGenerator gen(42);
    for(int y=-15;y<=29;++y) for(int x=-15;x<=29;++x) {
        const auto p=Building::center({x,y});
        auto tile=gen.getTileType(x,y);
        auto plant=gen.getVegetationType(x,y,tile);
        if(!rock && Tools::rock(tile) && !plant && w.deposit(Building::cell(p))==Loot::Count) {
            b.slots[0]={StonePickaxe,1};
            assert(w.useTool(StonePickaxe,p,p,b)=="Mining 1/2");
            full.slots[0]={StonePickaxe,1};
            assert(w.useTool(StonePickaxe,p,p,full)=="Inventory full");
            assert(w.terrainAt(p)==tile);
            assert(w.useTool(StonePickaxe,p,p,b)=="+2 Stones");
            assert(w.terrainAt(p)==TileType::Dirt);
            mined=p;
            rock=true;
        }
        if(!plant) continue;
        if(!tree && *plant==VegetationType::Oak) {
            auto aim=p-sf::Vector2f{0,54};
            if(w.oakAt(aim,p)!=p) continue;
            b.slots[0]={StoneAxe,1};
            assert(w.useTool(StoneKnife,aim,p,b)=="Equip a tool");
            for(int i=0;i<3;++i) w.useTool(StoneAxe,aim,p,b);
            assert(!w.oakAt(aim,p));
            felled=p;
            tree=true;
        }
        if(!bush && *plant==VegetationType::Bush) {
            auto aim=p-sf::Vector2f{0,32};
            b.slots[0]={StoneKnife,1};
            if(w.useTool(StoneKnife,aim,p,b)!="+1 Berry") continue;
            assert(!w.hasBushCover(aim));
            bush=true;
            cut=aim;
        }
    }
    std::cerr<<"Mine/tree/bush: "<<rock<<tree<<bush<<"\n";
    assert(rock && tree && bush);
    assert(Crafting::total(b,Wood)==1);
    w.update({8000,8000});
    w.update({0,0});
    assert(w.terrainAt(mined)==TileType::Dirt);
    assert(!w.oakAt(felled-sf::Vector2f{0,54},felled));
    assert(!w.hasBushCover(cut));
    b.slots[0]={StoneSpear,1};
    w.tiger.active=true;
    w.tiger.pos=mined;
    w.tiger.enter(Tiger::Leap);
    for(int i=0;i<3;++i) w.useTool(StoneSpear,mined,mined,b);
    assert(!w.tiger.active && w.tiger.search>0);
}
