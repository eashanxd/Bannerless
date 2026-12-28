#pragma once
#include "CraftingUI.hpp"

namespace Guide {
inline sf::FloatRect shortcut(int i) {
    return {{359.f+162*i,762},{158,34}};
}
inline sf::FloatRect trackerButton() { return {{1095,27},{80,29}}; }
inline sf::FloatRect closeHelp() { return {{842,154},{158,40}}; }

template<class Box, class Text>
void hud(const Loot::Bag& bag, const CraftingUI& crafting, sf::Vector2f mouse,
         Box box, Text text, sf::RenderTarget& out) {
    const sf::Color gold{247,196,106}, cream{255,241,213}, green{151,218,151};
    const sf::Color edge{132,99,62}, dark{30,23,19,240};
    const char* keys[]={"TAB","C","H"};
    const char* labels[]={"Inventory","Crafting","Controls"};
    for (int i=0;i<3;++i) {
        const auto r=shortcut(i);
        const float x=r.position.x;
        box(x,762,158,34,dark,r.contains(mouse)?cream:edge);
        box(x+7,768,36,22,gold);
        text(keys[i],x+(i?20:12),769,15,{39,28,21});
        text(labels[i],x+51,768,16,cream);
    }
    if (!crafting.tracking) {
        box(1012,24,162,35,dark,edge);
        text("[G] Show recipe",1023,31,16,gold);
        return;
    }
    const auto& r=crafting.recipe();
    Loot::Bag result;
    const auto status=Crafting::prepare(bag,r,result);
    box(849,22,332,177,dark,edge);
    text("CRAFTING GOAL",869,34,15,gold);
    text("[G] Hide",1099,34,14,trackerButton().contains(mouse)?cream:gold);
    text(Loot::names[r.output],869,58,23,cream);
    sf::VertexArray icons(sf::PrimitiveType::Triangles);
    Loot::icon(icons,r.output,{1137,83},5.2f);
    auto count=[&](int kind,int need,float x){
        const int have=Crafting::total(bag,kind);
        Loot::icon(icons,kind,{x,117},3.f);
        text(std::string(Loot::names[kind])+" "+std::to_string(have)+"/"+std::to_string(need),
             x+20,107,16,have>=need?green:cream);
    };
    count(Loot::Stick,r.sticks,881);
    count(Loot::Stone,r.stones,1032);
    out.draw(icons,sf::RenderStates(&Loot::sheet()));
    box(869,141,292,1,edge);
    if (status==Crafting::Status::Ready) {
        text("Ready! Press C, then click Craft.",869,155,15,green);
    } else if (status==Crafting::Status::Full) {
        text("Press Tab and drop an item with Q.",869,155,15,gold);
    } else {
        text("Walk to loose sticks and stones.",869,149,15,cream);
        text("Press F to pick them up.",869,170,15,gold);
    }
}

template<class Box, class Text>
void help(Box box,Text text,sf::Vector2f mouse) {
    const sf::Color gold{247,196,106}, cream{255,241,213}, muted{214,192,161};
    text("FIELD GUIDE",185,156,29,cream);
    text("PAUSED",727,165,17,muted);
    box(842,154,158,40,{67,49,36},closeHelp().contains(mouse)?cream:gold);
    text("[H]  Close",875,163,17,gold);
    box(185,211,815,152,{32,25,21});
    text("YOUR FIRST CRAFT",206,225,17,gold);
    text("1   Walk up to sticks and stones. Press F to collect each one.",206,255,17,cream);
    text("2   Press C and choose a recipe. A stone axe needs 2 sticks and 3 stones.",206,288,17,cream);
    text("3   Click Craft. Press C again to find your item in the inventory.",206,321,17,cream);
    auto line=[&](float x,int row,const char* key,const char* action) {
        const float y=424.f+row*37;
        text(key,x,y,16,gold);
        text(action,x+124,y,16,cream);
    };
    text("EXPLORING",188,383,18,muted);
    line(188,0,"W A S D","Move");
    line(188,1,"Shift","Sprint while moving");
    line(188,2,"Space","Jump");
    line(188,3,"F","Pick up nearby item");
    line(188,4,"1 - 6","Select hotbar slot");
    line(188,5,"E","Eat available food");
    line(188,6,"Q","Drop one item");
    text("INVENTORY & CRAFTING",600,383,18,muted);
    line(600,0,"Tab","Open or close inventory");
    line(600,1,"C","Switch crafting / inventory");
    line(600,2,"Left-click","Select, then place");
    line(600,3,"Shift+click","Move to bag or hotbar");
    line(600,4,"Right-click","Eat from that slot");
    line(600,5,"G","Show or hide recipe");
    line(600,6,"Esc","Close the current menu");
    box(185,691,815,1,{122,91,61});
    text("Choose a recipe to track its ingredients while you explore.",188,709,17,muted);
}
}
