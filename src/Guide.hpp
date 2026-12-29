#pragma once
#include <SFML/Graphics.hpp>

namespace Guide {
inline sf::FloatRect shortcut(int i) {
    return {{359.f+243*i,762},{239,34}};
}
inline sf::FloatRect closeHelp() { return {{842,154},{158,40}}; }

template<class Box, class Text>
void hud(sf::Vector2f mouse, Box box, Text text) {
    const sf::Color gold{247,196,106}, cream{255,241,213}, edge{132,99,62};
    for (int i=0;i<2;++i) {
        const auto r=shortcut(i);
        const float x=r.position.x;
        box(x,r.position.y,r.size.x,r.size.y,{30,23,19,240},r.contains(mouse)?cream:edge);
        box(x+49,768,36,22,gold);
        text(i?"H":"TAB",x+(i?62:54),769,15,{39,28,21});
        text(i?"Controls":"Inventory",x+95,768,16,cream);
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
    text("2   Hover over a nearby oak and left-click until an apple falls.",206,288,17,cream);
    text("3   Once it lands, press F to pick it up. Press E to eat.",206,321,17,cream);
    auto line=[&](float x,int row,const char* key,const char* action) {
        const float y=420.f+row*33;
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
    line(188,7,"M","Toggle minimap");
    text("INVENTORY & MENUS",600,383,18,muted);
    line(600,0,"Tab","Open or close inventory");
    line(600,1,"Hover","Inspect an item");
    line(600,2,"Left-click","Select, then place");
    line(600,3,"Shift+click","Move to bag or hotbar");
    line(600,4,"Right-click","Eat from that slot");
    line(600,5,"H","Toggle this guide");
    line(600,6,"Esc","Close the current menu");
    box(185,691,815,1,{122,91,61});
    text("Stand still near water. Aim at it and hold right-click for 2s to drink.",188,709,17,muted);
}
}
