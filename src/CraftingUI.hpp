#pragma once
#include "Crafting.hpp"
#include "Loot.hpp"

class CraftingUI {
    int selected = 0;
    bool made = false;
    sf::Clock timer;
    static sf::FloatRect row(int i) { return {{185,260.f+86*i},{279,76}}; }
    static sf::FloatRect button() { return {{515,630},{468,56}}; }
public:
    bool active = false;
    bool tracking = true;
    const Crafting::Recipe& recipe() const { return Crafting::recipes[selected]; }
    static sf::FloatRect tab() { return {{452,155},{184,43}}; }
    void resetMessage() { made=false; }
    void click(Loot::Bag& bag, sf::Vector2f point) {
        for (int i=0;i<int(Crafting::recipes.size());++i)
            if (row(i).contains(point)) {
                selected=i;
                tracking=true;
                resetMessage();
                return;
            }
        if (button().contains(point) &&
            Crafting::craft(bag,Crafting::recipes[selected])==Crafting::Status::Ready) {
            made=true;
            tracking=false;
            timer.restart();
        }
    }
    template<class Box,class Text>
    void draw(sf::RenderTarget& out,const Loot::Bag& bag,sf::Vector2f mouse,
              Box box,Text text) const {
        using namespace Crafting;
        const sf::Color gold{242,190,97},cream{251,237,207},muted{202,181,150};
        const sf::Color green{151,211,138},red{246,134,104},edge{102,77,55};
        sf::VertexArray icons(sf::PrimitiveType::Triangles);
        text("1. CHOOSE A RECIPE",185,222,16,gold);
        text("2. CHECK MATERIALS",515,222,16,gold);
        for (int i=0;i<int(recipes.size());++i) {
            const auto rect=row(i);
            const float y=rect.position.y;
            const auto& r=recipes[i];
            Loot::Bag trial;
            const auto status=prepare(bag,r,trial);
            box(185,y,279,76,i==selected?sf::Color{89,61,36}:sf::Color{35,27,24},
                rect.contains(mouse)?cream:i==selected?gold:edge);
            Loot::icon(icons,r.output,{226,y+38},6.f);
            text(Loot::names[r.output],273,y+13,19,cream);
            const bool ready=status==Status::Ready;
            text(ready?"Ready":status==Status::Full?"Bag full":"Need materials",
                 273,y+41,15,ready?green:muted);
        }
        const auto& r=recipes[selected];
        box(515,260,468,164,{33,26,23},edge);
        Loot::icon(icons,r.output,{596,342},14.f);
        text(Loot::category(r.output),686,290,16,gold);
        text(Loot::names[r.output],686,321,27,cream);
        text("Owned  "+std::to_string(total(bag,r.output)),686,367,17,muted);
        text(r.description,515,438,17,cream);
        text("INGREDIENTS",515,485,16,gold);
        text("HAVE / NEED",868,485,16,muted);
        auto ingredient=[&](int kind,int need,float y) {
            int have=total(bag,kind);
            Loot::icon(icons,kind,{537,y+20},4.f);
            text(Loot::names[kind],575,y+9,19,cream);
            text(std::to_string(have)+" / "+std::to_string(need),892,y+9,19,have>=need?green:red);
        };
        ingredient(Loot::Stick,r.sticks,514);
        ingredient(Loot::Stone,r.stones,564);
        Loot::Bag trial;
        const auto status=prepare(bag,r,trial);
        const bool ready=status==Status::Ready;
        const auto fill=button().contains(mouse)?cream:gold;
        box(515,630,468,56,ready?fill:sf::Color{59,46,38},ready?gold:edge);
        if (ready) text("CRAFT",720,643,22,{43,30,21});
        else text(status==Status::Full?"Make room in your bag":"Missing ingredients",629,645,19,muted);
        if (made && timer.getElapsedTime().asSeconds()<2.f)
            text(std::string("Crafted  +1  ")+Loot::names[r.output],515,709,18,green);
        else if (ready) text("Click Craft to add one to your inventory.",515,710,16,muted);
        else if (status==Status::Full) text("Press C to manage your inventory.",515,710,16,muted);
        else text("Esc to explore. Pick up materials with F.",515,710,16,muted);
        text(tracking ? "[G] Tracking this recipe" : "[G] Track this recipe",185,710,16,gold);
        out.draw(icons,sf::RenderStates(&Loot::sheet()));
    }
};
