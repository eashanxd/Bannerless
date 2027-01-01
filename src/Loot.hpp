#pragma once
#include "Inventory.hpp"
#include "Chunk.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <random>
#include <string>
#include <stdexcept>

namespace Loot {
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
            int kind = (rng()%2 || t.getType()==TileType::Gravel ||
                        t.getType()==TileType::RockyGrass) ? Stone : Stick;
            if (forest && rng()%2) kind = Berries;
            list.push_back({p,kind});
        }
    }
    void unload(int x,int y) { active.erase({x,y}); }
    static bool blocksTile(const Drop& d,sf::FloatRect area) {
        return (d.kind==Stick || d.kind==Stone) && area.contains(d.pos);
    }
    bool blocksBuilding(sf::FloatRect area,float tile) const {
        const auto it=active.find(key(area.getCenter(),tile));
        if (it==active.end()) return false;
        return std::any_of(it->second.begin(),it->second.end(),
            [&](const Drop& d){return blocksTile(d,area);});
    }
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
        if (!bag.add(d->kind)) return false;
        list.erase(list.begin()+(d-list.data()));
        changed[k]=list;
        return true;
    }
    bool landApple(sf::Vector2f p,float tile) {
        const auto k=key(p,tile);
        auto it=active.find(k);
        if (it==active.end()) return false;
        it->second.push_back({p,Apple});
        changed[k]=it->second;
        return true;
    }
    bool drop(Bag& bag,int slot,sf::Vector2f p,float tile) {
        if (slot < 0 || slot >= Bag::size || bag.slots[slot].empty()) return false;
        auto k=key(p,tile);
        auto it=active.find(k);
        if (it==active.end()) return false;
        it->second.push_back({p,bag.slots[slot].kind});
        bag.slots[slot].removeOne();
        changed[k]=it->second;
        return true;
    }
    void draw(sf::RenderWindow& window) const;
};

// Keep the source sheet untouched. Mask only background connected to cell edges.
struct Atlas {
    sf::Texture texture;
    sf::Vector2u base, tools;
};
inline const Atlas& atlas() {
    static const Atlas data = [] {
        sf::Image image("assets/tilesets/items.png");
        const auto size = image.getSize();
        const unsigned w=size.x/4, h=size.y/4;
        if (w<32 || h<32) throw std::runtime_error("Expected the original 4x4 reference sheet");
        for(unsigned row=0;row<4;++row) for(unsigned col=0;col<4;++col) {
            const unsigned left=col*w, top=row*h;
            const unsigned margin=std::min(w,h)/32;
            std::vector<sf::Vector2u> queue;
            auto add=[&](unsigned x,unsigned y) {
                sf::Vector2u p{left+x,top+y};
                auto c=image.getPixel(p);
                if (!c.a) return;
                const bool border=x<margin || x>=w-margin || y<margin || y>=h-margin;
                if (!border && (c.r<215 || c.g<196 || c.b<157)) return;
                image.setPixel(p,sf::Color::Transparent);
                queue.push_back({x,y});
            };
            add(0,0);
            while(!queue.empty()) {
                auto p=queue.back();
                queue.pop_back();
                if(p.x) add(p.x-1,p.y);
                if(p.y) add(p.x,p.y-1);
                if(p.x+1<w) add(p.x+1,p.y);
                if(p.y+1<h) add(p.x,p.y+1);
            }
        }
        // Pack the source sheets once so world drops and UI can share one batch.
        sf::Image tools("assets/tilesets/crafting.png");
        auto t=tools.getSize();
        sf::Image minerals("assets/tilesets/minerals.png");
        sf::Image combined({size.x+t.x+32,std::max(size.y,t.y)},sf::Color::Transparent);
        if (!combined.copy(image,{0,0}) || !combined.copy(tools,{size.x,0}) || !combined.copy(minerals,{size.x+t.x,0}))
            throw std::runtime_error("Could not build item atlas");
        sf::Texture result(combined);
        result.setSmooth(false);
        return Atlas{std::move(result),size,t};
    }();
    return data;
}
inline const sf::Texture& sheet() { return atlas().texture;
}

inline void icon(sf::VertexArray& mesh,int kind,sf::Vector2f p,float scale) {
    constexpr int cells[Count]={1,0,8,9,0,1,2,3,4,0,1,2,3};
    const int cell=cells[kind];
    const bool mineral=kind>=IronOre;
    const bool crafted=kind>=StoneAxe && !mineral;
    const auto& atex=atlas();
    const auto size=mineral ? sf::Vector2u{32,32} : crafted ? atex.tools : atex.base;
    const int cols=mineral ? 2 : crafted ? 3 : 4;
    const float w=float(size.x/cols), h=float(size.y/cols);
    const float x=(mineral ? atex.base.x+atex.tools.x : crafted ? atex.base.x : 0)+(cell%cols)*w;
    const float y=(cell/cols)*h, r=5.f*scale;
    const sf::Vertex a{{p.x-r,p.y-r},sf::Color::White,{x,y}};
    const sf::Vertex b{{p.x+r,p.y-r},sf::Color::White,{x+w,y}};
    const sf::Vertex c{{p.x-r,p.y+r},sf::Color::White,{x,y+h}};
    const sf::Vertex d{{p.x+r,p.y+r},sf::Color::White,{x+w,y+h}};
    for(auto v:{a,b,c,c,b,d}) mesh.append(v);
}
inline void Ground::draw(sf::RenderWindow& window) const {
    const auto& v=window.getView();
    sf::FloatRect view(v.getCenter()-v.getSize()/2.f,v.getSize());
    sf::VertexArray mesh(sf::PrimitiveType::Triangles);
    for(const auto& entry:active)
        for(const auto& d:entry.second)
            if(view.contains(d.pos)) icon(mesh,d.kind,d.pos,3.f);
    window.draw(mesh, sf::RenderStates(&sheet()));
}
}
