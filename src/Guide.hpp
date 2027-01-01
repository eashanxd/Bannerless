#pragma once
#include <SFML/Graphics.hpp>

namespace Guide {
inline sf::FloatRect shortcut(int i) {
    return {{359.f+162*i,762},{158,34}};
}
inline sf::FloatRect closeHelp() { return {{842,154},{158,40}}; }

template<class Box, class Text>
void hud(sf::Vector2f mouse, Box box, Text text) {
    const sf::Color gold{247,196,106}, cream{255,241,213}, edge{132,99,62};
    constexpr const char* keys[]={"TAB","B","H"};
    constexpr const char* titles[]={"Inventory","Craft","Controls"};
    for (int i=0;i<3;++i) {
        const auto r=shortcut(i);
        const float x=r.position.x;
        box(x,r.position.y,r.size.x,r.size.y,r.contains(mouse)?sf::Color{90,61,34}:sf::Color{30,23,19,240},r.contains(mouse)?cream:(i==1?gold:edge));
        box(x+10,768,36,22,gold);
        text(keys[i],x+(i?23:15),769,15,{39,28,21});
        text(titles[i],x+55,768,16,cream);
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
    text("FOOD & WATER",206,225,17,gold);
    text("1   Gather berries in forests. Apples only come from oak trees.",206,255,17,cream);
    text("2   Aim at a nearby oak and tap E until an apple falls.",206,288,17,cream);
    text("3   Once it lands, press E to pick it up. Press F to eat.",206,321,17,cream);
    auto line=[&](float x,int row,const char* key,const char* action) {
        const float y=420.f+row*33;
        text(key,x,y,16,gold);
        text(action,x+124,y,16,cream);
    };
    text("EXPLORING",188,383,18,muted);
    line(188,0,"W A S D","Move");
    line(188,1,"Shift","Sprint while moving");
    line(188,2,"Space","Jump");
    line(188,3,"E","Interact / pick up");
    line(188,4,"1 - 6","Select hotbar slot");
    line(188,5,"F","Eat available food");
    line(188,6,"Q","Drop one item");
    line(188,7,"M","Toggle minimap");
    text("INVENTORY & MENUS",600,383,18,muted);
    line(600,0,"Tab","Open or close inventory");
    line(600,1,"Hover","Inspect an item");
    line(600,2,"Left-click","Select, then place");
    line(600,3,"Shift+click","Move to bag or hotbar");
    line(600,4,"Right-click","Eat from that slot");
    line(600,5,"H","Toggle this guide");
    line(600,6,"Esc","Close the current menu");
    line(600,7,"B","Hand crafting");
    box(185,691,815,1,{122,91,61});
    text("Hold E to drink. T at table for tools. Equip with 1-6 and left-click to use.",188,709,17,muted);
}
}
