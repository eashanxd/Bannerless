#pragma once
#include "World.hpp"
#include <cmath>

// North stays up. The texture scrolls under the fixed circular viewport.
class Minimap {
    static constexpr int pixels=4, tiles=56, side=tiles*pixels;
    static constexpr float radius=85.f;
    TerrainGenerator generator;
    sf::Texture terrain{sf::Vector2u{side,side}};
    sf::Vector2i origin{};
    bool valid=false;

    static sf::Color ink(TileType type) {
        switch(type) {
            case TileType::DeepWater: return {45,113,181};
            case TileType::FloatingLeaves: return {53,138,184};
            case TileType::LilyPad: return {75,163,169};
            case TileType::Sand: return {243,205,131};
            case TileType::ForestGrass: return {63,120,70};
            case TileType::Moss: return {74,128,67};
            case TileType::DryGrass: return {170,177,95};
            case TileType::DirtPath: return {210,168,106};
            case TileType::RockyDirt:
            case TileType::Mud:
            case TileType::Dirt: return {158,127,84};
            case TileType::CrackedStone:
            case TileType::Gravel:
            case TileType::MossyStone: return {140,138,132};
            case TileType::RockyGrass:
            case TileType::FallenLeaves: return {129,166,83};
            default: return {141,181,83};
        }
    }
    void refresh(const World& world,sf::Vector2f pos) {
        // A margin lets the player walk several tiles between texture uploads.
        const sf::Vector2i tile{int(std::floor(pos.x)),int(std::floor(pos.y))};
        const auto delta=tile-origin-sf::Vector2i{tiles/2,tiles/2};
        if(valid && std::abs(delta.x)<6 && std::abs(delta.y)<6) return;
        origin=tile-sf::Vector2i{tiles/2,tiles/2};
        sf::Image image({side,side});
        for(int j=0;j<tiles;++j) for(int i=0;i<tiles;++i) {
            const auto x=origin.x+i, y=origin.y+j;
            auto type=world.terrainAt(sf::Vector2f{x+.5f,y+.5f}*World::TILE_PIXELS);
            auto color=ink(type);
            const auto plant=generator.getVegetationType(x,y,type);
            const bool tree=plant && *plant!=VegetationType::Bush && *plant!=VegetationType::Stump;
            for(int v=0;v<pixels;++v) for(int u=0;u<pixels;++u) {
                auto c=color;
                if(tree && ((u==1 || u==2) || v==1 || v==2))
                    c=v==0 ? sf::Color{72,114,49} : sf::Color{33,79,48};
                image.setPixel({unsigned(i*pixels+u),unsigned(j*pixels+v)},c);
            }
        }
        terrain.update(image);
        valid=true;
    }

public:
    explicit Minimap(std::uint32_t seed):generator(seed) {}
    bool visible=true;
    void draw(sf::RenderTarget& target,const World& world,sf::Vector2f feet,
              sf::Vector2f facing,const sf::Font& font) {
        if(!visible) return;
        const auto pos=feet/World::TILE_PIXELS;
        refresh(world,pos);
        const auto uv=(pos-sf::Vector2f(origin))*float(pixels);
        const sf::Vector2f center{target.getDefaultView().getSize().x-113.f,116.f};
        const sf::Color gold{243,181,65},light{255,233,153},brown{50,26,15};
        auto disk=[&](float r,sf::Color c) {
            sf::CircleShape shape(r,96);
            shape.setOrigin({r,r});
            shape.setPosition(center);
            shape.setFillColor(c);
            target.draw(shape);
        };
        disk(97,brown);
        disk(95,gold);
        disk(93,{126,69,28});
        disk(89,light);
        disk(87,brown);
        sf::VertexArray map(sf::PrimitiveType::TriangleFan);
        map.append({center,sf::Color::White,uv});
        constexpr float tau=6.283185307f;
        for(int i=0;i<=96;++i) {
            const float angle=i*tau/96.f;
            const auto offset=sf::Vector2f{std::sin(angle),-std::cos(angle)}*radius;
            map.append({center+offset,sf::Color::White,uv+offset});
        }
        target.draw(map,sf::RenderStates(&terrain));

        sf::VertexArray trim(sf::PrimitiveType::Triangles);
        auto triangle=[&](sf::Vector2f a,sf::Vector2f b,sf::Vector2f c,sf::Color color) {
            for(auto p:{a,b,c}) trim.append({p,color});
        };
        for(int i=0;i<32;++i) {
            float angle=i*tau/32.f;
            sf::Vector2f n{std::sin(angle),-std::cos(angle)},t{-n.y,n.x};
            const float half=i%8==0 ? 5.f : i%4==0 ? 3.f : 1.5f;
            triangle(center+n*94.f-t*half,center+n*94.f+t*half,
                     center+n*(89.f-half),i%4==0 ? light : gold);
        }
        auto arrow=[&](float scale,sf::Color color) {
            const sf::Vector2f cross{-facing.y,facing.x};
            for(float sign:{-1.f,1.f})
                triangle(center+facing*scale,center-facing*(scale*.28f),
                         center-facing*(scale*.72f)+cross*(sign*scale*.64f),color);
        };
        arrow(15.f,brown);
        arrow(12.f,sf::Color::White);
        arrow(8.f,{208,39,49});
        target.draw(trim);
        sf::Text north(font,"N",16);
        north.setFillColor(light);
        north.setOutlineColor(brown);
        north.setOutlineThickness(2);
        north.setPosition(center+sf::Vector2f{-5,-110});
        target.draw(north);
    }
};
