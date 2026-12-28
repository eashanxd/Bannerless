#pragma once
#include "Chunk.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <random>
#include <string>

namespace Loot {
enum Kind { Berries, Apple, Stick, Stone, Count };
inline constexpr const char* names[] = {"Berries", "Apple", "Stick", "Stone"};
inline constexpr int nutrition[] = {12, 22, 0, 0};
struct Bag {
    std::array<int, Count> qty{};
    int selected{};
    int food() const {
        if (nutrition[selected] && qty[selected]) return selected;
        return qty[Berries] ? Berries : qty[Apple] ? Apple : -1;
    }
};
struct Drop { sf::Vector2f pos; int kind; };

// Only changed chunks need to survive unloading. Other chunks regenerate from seed.
class Ground {
    using Key = std::pair<int,int>;
    using List = std::vector<Drop>;
    std::map<Key,List> active, changed;
    static Key key(sf::Vector2f p, float tile) {
        const float size = tile * Chunk::SIZE;
        return {int(std::floor(p.x/size)), int(std::floor(p.y/size))};
    }
public:
    void load(const Chunk& chunk, unsigned seed, float tile) {
        const int x = chunk.getChunkX(), y = chunk.getChunkY();
        const Key k{x,y};
        if (auto it = changed.find(k); it != changed.end()) {
            active[k] = it->second;
            return;
        }
        auto& list = active[k];
        list.clear();
        std::mt19937 rng(seed ^ 0xeaf518bdU);
        for (int n=0; n<100 && list.size()<7; ++n) {
            const int i=1+rng()%(Chunk::SIZE-2), j=1+rng()%(Chunk::SIZE-2);
            const auto& t = chunk.getTile(i,j);
            if (t.isWater()) continue;
            const sf::Vector2f site{x*Chunk::SIZE+i+.5f,y*Chunk::SIZE+j+.5f};
            const auto& plants = chunk.getVegetation();
            if (std::any_of(plants.begin(),plants.end(),[&](const auto& v){
                return (site-v.getPosition()).lengthSquared()<2.25f;
            })) continue;
            const auto p = site*tile;
            if (std::any_of(list.begin(),list.end(),[&](const Drop& d){
                return (p-d.pos).lengthSquared()<tile*tile*4;
            })) continue;
            // The terrain generator uses both grass and moss in woodlands.
            const bool forest = t.getType()==TileType::ForestGrass ||
                                t.getType()==TileType::Moss;
            const bool nearOak = std::any_of(plants.begin(),plants.end(),[&](const auto& v){
                return v.getType()==VegetationType::Oak &&
                       (site-v.getPosition()).lengthSquared()<=9.f;
            });
            int kind = (rng()%2 || t.getType()==TileType::Gravel ||
                        t.getType()==TileType::RockyGrass) ? Stone : Stick;
            if (nearOak && forest) kind = rng()%2 ? Apple : Berries;
            else if (nearOak && rng()%2) kind = Apple;
            else if (forest && rng()%2) kind = Berries;
            list.push_back({p,kind});
        }
    }
    void unload(int x,int y) { active.erase({x,y}); }
    const Drop* nearest(sf::Vector2f p) const {
        const Drop* found=nullptr;
        float best=68.f*68.f;
        for (const auto& entry:active)
            for (const auto& d:entry.second) {
                const float dist=(p-d.pos).lengthSquared();
                if (dist<best) { best=dist; found=&d; }
            }
        return found;
    }
    bool take(Bag& bag,sf::Vector2f p,float tile) {
        const auto* d=nearest(p);
        if (!d) return false;
        const auto k=key(d->pos,tile);
        auto& list=active.at(k);
        bag.selected=d->kind;
        ++bag.qty[bag.selected];
        list.erase(list.begin()+(d-list.data()));
        changed[k]=list;
        return true;
    }
    bool drop(Bag& bag,sf::Vector2f p,float tile) {
        if (!bag.qty[bag.selected]) return false;
        auto k=key(p,tile);
        auto it=active.find(k);
        if (it==active.end()) return false;
        --bag.qty[bag.selected];
        it->second.push_back({p,bag.selected});
        changed[k]=it->second;
        return true;
    }
    void draw(sf::RenderWindow& window) const;
};

// Pixel icons share the same palette on the ground and in the quick bar.
inline void icon(sf::VertexArray& mesh,int kind,sf::Vector2f p,float s) {
    static constexpr const char* art[Count][8] = {
        {"..gg..g.","...GGg..",".##.#...","#Pr##Pr#","#rr#prr#",".##Pr##.","..#rr#..","...##..."},
        {"....bgg.","....bG..",".###.##.","#Prrrrr#","#Prrrrr#","#rrrprp#",".#rppp#.","..##.#.."},
        {"......#.","...#.#b#","...#bB#.","...#B#..","..#Bb##.",".#Bb###.","#Bb#....",".##....."},
        {"........","..####..",".#WWss#.","#Wssssd#","#sssddd#","#sddddd#",".######.","........"}
    };
    static const std::string codes="#gGPrpbBWsd";
    static const sf::Color colors[]={{39,31,39},{163,221,78},{61,126,59},{255,198,173},
        {246,65,68},{151,32,63},{158,92,47},{245,186,95},{229,237,233},{156,170,182},{84,95,120}};
    for(int y=0;y<8;++y) for(int x=0;x<8;++x) {
        const auto index=codes.find(art[kind][y][x]);
        if(index==std::string::npos) continue;
        const auto a=p+sf::Vector2f{float(x-4),float(y-4)}*s;
        const sf::Vector2f b{a.x+s,a.y},c{a.x,a.y+s},d{a.x+s,a.y+s};
        for(auto v:{a,b,c,c,b,d}) mesh.append({v,colors[index]});
    }
}
inline void Ground::draw(sf::RenderWindow& window) const {
    const auto& v=window.getView();
    sf::FloatRect view(v.getCenter()-v.getSize()/2.f,v.getSize());
    sf::VertexArray mesh(sf::PrimitiveType::Triangles);
    for(const auto& entry:active)
        for(const auto& d:entry.second)
            if(view.contains(d.pos)) icon(mesh,d.kind,d.pos,3.f);
    window.draw(mesh);
}
}
