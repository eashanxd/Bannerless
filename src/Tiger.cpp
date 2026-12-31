#include "Tiger.hpp"

// Crop frames individually so the extended paw stays inside the leap frame.
void Tiger::draw(sf::RenderTarget& window) const {
    if (!active) return;
    static const sf::Texture sheet{"assets/tilesets/tiger.png"};
    struct Frame { int x,y,w,h; };
    static constexpr Frame frames[]{
        {0,80,405,245},{409,80,408,245},{821,80,430,245},
        {0,530,408,198},{414,530,398,202},{819,450,432,301},
        {0,900,462,235},{465,853,355,347},{850,853,400,338}
    };
    int index=0;
    float lift=0;
    if (state==Chase) index=1+int(stride*9)%2;
    if (state==Crouch) index=elapsed<windup*.46f ? 3 : 4;
    if (state==Leap) {
        float t=elapsed/flight;
        index=t<.26f ? 5 : t<.73f ? 6 : 7;
        lift=4*t*(1-t)*30;
    }
    if (state==Recover && elapsed<.34f) index=elapsed<.19f ? 8 : 3;
    auto f=frames[index];
    sf::Sprite body(sheet,{{f.x,f.y},{f.w,f.h}});
    body.setOrigin({f.w*.5f,float(f.h)});
    body.setScale({left ? -.22f : .22f,.22f});
    body.setPosition(pos-sf::Vector2f{0,lift});
    sf::CircleShape shadow(1.f,24);
    shadow.setOrigin({1,1});
    shadow.setScale({26-lift*.2f,6});
    shadow.setPosition(pos);
    shadow.setFillColor({20,12,5,80});
    window.draw(shadow);
    window.draw(body);
}
