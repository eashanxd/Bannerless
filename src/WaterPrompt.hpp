#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include "Hydration.hpp"
#include <string>

inline void waterPrompt(sf::RenderTarget& target,const sf::Font& font,
                        float progress,bool still,bool well) {
    const auto center=target.getDefaultView().getCenter()+sf::Vector2f{0,113};
    const bool drinking=progress>0;
    const std::string effect=well ? "Well +"+std::to_string(Hydration::wellGain) :
        "Pond -"+std::to_string(Hydration::pondLoss);
    const std::string hint=effect+" hydration   "+(drinking ? "Drinking..." :
        still ? "[Hold E]" : "Stand still to drink");
    sf::Text text(font,hint,16);
    const float width=text.getLocalBounds().size.x+(drinking?64.f:30.f);
    sf::RectangleShape plate({width,40});
    plate.setPosition(center-sf::Vector2f{width/2,20});
    plate.setFillColor({20,30,38,235});
    const auto accent=well ? sf::Color{100,205,235} : sf::Color{255,141,96};
    plate.setOutlineColor(accent);
    text.setFillColor(accent);
    plate.setOutlineThickness(-1.f);
    target.draw(plate);
    text.setPosition(plate.getPosition()+sf::Vector2f{drinking?49.f:15.f,9});
    target.draw(text);
    if (!drinking) return;
    const auto pivot=plate.getPosition()+sf::Vector2f{24,20};
    auto arc=[&](float fraction,sf::Color color){
        sf::VertexArray ring(sf::PrimitiveType::TriangleStrip);
        for(int i=0;i<=64;++i){
            const float angle=6.2831853f*fraction*i/64.f;
            const sf::Vector2f dir{std::sin(angle),-std::cos(angle)};
            ring.append({pivot+dir*9.f,color});
            ring.append({pivot+dir*13.f,color});
        }
        target.draw(ring);
    };
    arc(1.f,{54,77,94});
    arc(progress,accent);
}
