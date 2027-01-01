#include "../src/World.hpp"
#include "../src/FurnaceUI.hpp"
#include "../src/Tools.hpp"
#include <cassert>
#include <iostream>
using namespace Loot;
int main(){
    Bag b;
    b.slots[0]={StonePickaxe,1};
    World world(42);
    world.update({0,0});
    int irons=0,coals=0,plain=0;
    Building::Cell ore{},coal{};
    for(int x=-64;x<128;++x) for(int y=-64;y<128;++y) {
        Building::Cell c{x,y};
        auto tile=world.terrainAt(Building::center(c));
        if(tile!=TileType::CrackedStone && tile!=TileType::MossyStone) {
            assert(world.deposit(c)==Count);
            continue;
        }
        if(world.deposit(c)==IronOre){ irons++; ore=c; }
        else if(world.deposit(c)==Coal){ coals++; coal=c; }
        else ++plain;
    }
    std::cerr<<"iron/coal/stone "<<irons<<"/"<<coals<<"/"<<plain<<"\n";
    assert(irons && coals && plain>4*(irons+coals));
    for(auto c:{ore,coal}) {
        const auto p=Building::center(c);
        world.update(p);
        const auto kind=world.deposit(c);
        assert(kind==IronOre || kind==Coal);
        assert(world.depositScale(c)==3.2f);
        assert(world.useTool(StonePickaxe,p,p,b)=="Mining 1/2");
        assert(world.depositScale(c)==1.6f);
        world.update({9000,9000});
        world.update(p);
        assert(world.deposit(c)==kind && world.depositScale(c)==1.6f);
        Bag full;
        for(auto& slot:full.slots) slot={Apple,16};
        full.slots[0]={StonePickaxe,1};
        full.slots[1]={};
        assert(world.useTool(StonePickaxe,p,p,full)=="Inventory full");
        assert(full.slots[1].empty() && world.deposit(c)==kind && world.depositScale(c)==1.6f);
        world.useTool(StonePickaxe,p,p,b);
        assert(world.depositScale(c)==0.f);
        assert(world.deposit(c)==Count);
    }
    world.update({9000,9000});
    world.update({0,0});
    assert(world.deposit(ore)==Count && world.deposit(coal)==Count);
    assert(Crafting::total(b,IronOre)==1 && Crafting::total(b,Coal)==1 && Crafting::total(b,Stone)==4);
    Building::Settlement s;
    s.objects[{0,0}]={1};
    FurnaceUI ui;
    ui.station=&s.objects.at({0,0});
    auto& f=ui.station->furnace;
    ui.click(b,ui.wood().getCenter());
    assert(f.empty() && Crafting::total(b,IronOre)==1);
    ui.click(b,ui.coal().getCenter());
    assert(f.busy() && f.heat==2 && ui.station->active);
    assert(!s.dismantle({0,0},b));
    for(int i=0;i<3;++i) b.add(IronOre);
    b.add(Wood);
    ui.click(b,ui.wood().getCenter());
    assert(Crafting::total(b,IronOre)==3);
    f.tick(4);
    assert(!f.output);
    f.tick(1);
    assert(f.output==1 && !f.busy());
    for(int i=0;i<2;++i) {
        ui.click(b,ui.wood().getCenter());
        f.tick(6);
    }
    assert(f.heat==0 && f.output==3 && Crafting::total(b,Wood)==1);
    ui.click(b,ui.wood().getCenter());
    f.tick(5);
    f.tick(50);
    assert(f.output==4 && Crafting::total(b,Wood)==0);
    Bag full;
    for(auto& slot:full.slots) slot={Apple,16};
    assert(!f.collect(full) && f.output==4);
    assert(!s.dismantle({0,0},b));
    ui.click(b,ui.collect().getCenter());
    assert(Crafting::total(b,IronIngot)==4 && f.empty());
    assert(s.dismantle({0,0},b));
    sf::VertexArray icons(sf::PrimitiveType::Triangles);
    for(int k=IronOre;k<Count;++k) icon(icons,k,{0,0},4);
    assert(icons.getVertexCount()==24);
}
