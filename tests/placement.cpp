#include "../src/Placement.hpp"
#include "../src/Loot.hpp"
#include <cassert>
int main() {
    for(auto t:{TileType::Grass,TileType::FallenLeaves,TileType::RockyGrass,
                TileType::RockyDirt,TileType::Moss,TileType::Gravel,TileType::Flowers})
        assert(Placement::dry(t));
    for(auto t:{TileType::DeepWater,TileType::FloatingLeaves,TileType::LilyPad})
        assert(!Placement::dry(t));
    sf::FloatRect area{{-48,0},{48,48}};
    for(auto k:{Loot::Stick,Loot::Stone}) {
        assert(Loot::Ground::blocksTile({{-47,47},k},area));
        assert(!Loot::Ground::blocksTile({{0,24},k},area));
    }
    for(auto k:{Loot::Apple,Loot::Berries})
        assert(!Loot::Ground::blocksTile({{-24,24},k},area));
    for(auto t:{VegetationType::Oak,VegetationType::DarkOak,VegetationType::Pine,
                VegetationType::Bush,VegetationType::Birch,VegetationType::Stump}) {
        assert(Placement::obstructs(Vegetation(t,{-.5f,.5f}),area,48));
        assert(!Placement::obstructs(Vegetation(t,{.5f,.5f}),area,48));
    }
    assert(Placement::obstructs(Vegetation(VegetationType::Oak,{.1f,.5f}),area,48));
    assert(!Placement::obstructs(Vegetation(VegetationType::Oak,{-.5f,1.5f}),area,48));
}
