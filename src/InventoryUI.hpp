#pragma once
#include "CraftingUI.hpp"
#include "FurnaceUI.hpp"
#include "Loot.hpp"
#include "Guide.hpp"
#include "Construction.hpp"
#include "Player.hpp"

class InventoryUI {
    using Bag = Loot::Bag;
    int picked = -1;
    static sf::Vector2f position(int i) {
        return {452.f + (i%6)*91.f, i<6 ? 615.f : 239.f + ((i-6)/6)*82.f};
    }
public:
    bool open = false;
    CraftingUI tools;
    FurnaceUI smelter;
    bool building=false, atTable=false, construction=false;
    bool helpOpen = false;
    void help() {
        if (helpOpen) { toggle(); return; }
        open = helpOpen = true;
        cancel();
    }
    void toggle() { smelter={}; tools.active=false; construction=atTable=building=false; open = !open; helpOpen = false; picked = -1; }
    void cancel() { picked = -1; }
    static int hit(sf::Vector2f p) {
        for (int i=0; i<Bag::size; ++i)
            if (sf::FloatRect(position(i),{82,74}).contains(p)) return i;
        return -1;
    }
    int dropSlot(const Bag& bag, sf::Vector2f mouse) const {
        if (open && picked >= 0) return picked;
        if (open && hit(mouse) >= 0) return hit(mouse);
        return bag.selected;
    }
    void click(Player& player, sf::Vector2f point, sf::Mouse::Button button, bool shift) {
        if (!open) {
            if (button!=sf::Mouse::Button::Left) return;
            if (Guide::shortcut(0).contains(point)) toggle();
            else if (Guide::shortcut(2).contains(point)) help();
            return;
        }
        if (helpOpen) {
            if (button==sf::Mouse::Button::Left && Guide::closeHelp().contains(point)) toggle();
            return;
        }
        auto& bag = player.bag;
        int i = hit(point);
        if (i < 0) { cancel(); return; }
        if (button == sf::Mouse::Button::Right) {
            player.eat(i);
            cancel();
        } else if (button == sf::Mouse::Button::Left) {
            if (shift) { bag.transfer(i); cancel(); }
            else if (picked >= 0) { bag.move(picked,i); cancel(); }
            else {
                if (i < Bag::bar) bag.selected = i;
                if (!bag.slots[i].empty()) picked = i;
            }
        }
    }
    void draw(sf::RenderTarget& out, const sf::Font& font, const Player& player,
              sf::Vector2f mouse, const std::string& notice) const {
        const auto& bag = player.bag;
        const sf::Color gold{242,190,97}, cream{251,237,207}, muted{202,181,150};
        auto box = [&](float x,float y,float w,float h,sf::Color fill,
                       sf::Color edge=sf::Color::Transparent) {
            sf::RectangleShape r({w,h});
            r.setPosition({x,y});
            r.setFillColor(fill);
            r.setOutlineColor(edge);
            r.setOutlineThickness(-2);
            out.draw(r);
        };
        auto text = [&](std::string value,float x,float y,unsigned n,sf::Color color) {
            sf::Text t(font,value,n);
            t.setFillColor(color);
            t.setPosition({x,y});
            out.draw(t);
        };
        const int hover = open ? hit(mouse) : -1;
        if (open) {
            box(0,0,1200,900,{11,10,14,184});
            box(153,139,894,636,{8,6,5,155});
            box(145,130,894,636,{42,31,27},{179,131,71});
            box(155,140,874,616,{48,36,30},{94,69,48});
            if (smelter.station) { smelter.draw(out,bag,mouse,box,text); return; }
            if (building) {
                if (tools.active) { tools.draw(out,bag,mouse,box,text); return; }
                if (construction) Construction::menu(out,bag,mouse,box,text);
                else Building::menu(out,bag,atTable,mouse,box,text);
                if (atTable) {
                    const auto tab=Building::card(15);
                    const auto p=tab.position;
                    const bool top=tab.contains(mouse) && mouse.y<p.y+50;
                    box(p.x,p.y,204,47,{83,55,31},top?cream:gold);
                    text(construction?"[C] Workstations":"[C] Construction",p.x+14,p.y+12,17,gold);
                    box(p.x,p.y+51,204,48,{83,55,31},tab.contains(mouse)&&!top?cream:gold);
                    text("[T] Stone tools",p.x+14,p.y+63,17,gold);
                }
                return;
            }
            if (helpOpen) { Guide::help(box,text,mouse); return; }
            text("INVENTORY",184,159,29,cream);
            text("PAUSED    [TAB / ESC] Close",759,168,16,gold);
            box(185,205,814,2,{106,77,52});
            text("TRAVELLER",185,216,15,gold);
            box(185,239,233,192,{29,25,23},{105,79,54});
            sf::Sprite portrait(player.portraitTexture(),{{0,0},{48,48}});
            portrait.setPosition({206,239});
            portrait.setScale({4,4});
            out.draw(portrait);
            text("EQUIPMENT   /   LOCKED",185,446,15,muted);
            const char* gear[]={"Head","Chest","Boots","Weapon"};
            for (int i=0;i<4;++i) {
                float x=185+120*(i%2), y=471+37*(i/2);
                box(x,y,113,32,{37,29,26},{81,62,48});
                text(gear[i],x+10,y+6,15,muted);
            }
            text("BACKPACK",452,216,15,gold);
            int used=0;
            for(int i=6;i<Bag::size;++i) used+=!bag.slots[i].empty();
            text(std::to_string(used)+" / 24",916,216,15,muted);
            text("HOTBAR",452,585,15,gold);
            const int focus=hover>=0 ? hover : picked>=0 ? picked : bag.selected;
            const auto& s=bag.slots[focus];
            box(185,562,233,127,{36,28,25});
            if (!s.empty()) {
                text(Loot::names[s.kind],198,575,17,cream);
                text(std::to_string(s.qty)+" / "+std::to_string(Loot::capacity[s.kind]),337,580,15,gold);
                text(Loot::notes[s.kind],198,611,15,muted);
                const int food=Loot::nutrition[s.kind];
                text(food ? "+"+std::to_string(food)+" hunger" : Loot::category(s.kind),198,647,16,gold);
            } else {
                text("Empty slot",198,578,19,cream);
                text(picked>=0 ? "Click to place" : "Hover to inspect",198,615,16,muted);
            }
            text("Click item, then slot   Shift+click transfer   Right-click eat   Q drop   H help",185,715,17,cream);
        } else {
            Guide::hud(mouse,box,text);
            const auto craft=Guide::shortcut(1);
            Building::draw(out,{0,true},craft.position+sf::Vector2f{132,17},sf::Color::White,1.5f);
            box(359,801,482,91,{24,19,17,224},{122,94,63});
            const int food=bag.food();
            text(std::string("[1-6] Select   [Q] Drop   [F] ")+(food<0 ? "No food" :
                std::string("Eat ")+Loot::names[bag.slots[food].kind]),379,866,15,cream);
        }
        sf::VertexArray icons(sf::PrimitiveType::Triangles);
        for (int i=0;i<(open ? Bag::size : Bag::bar);++i) {
            auto p=open ? position(i) : sf::Vector2f{369.f+i*78.f,809.f};
            const float w=open ? 82 : 72, h=open ? 74 : 53;
            const auto& s=bag.slots[i];
            const bool active=picked==i || (picked<0 && bag.selected==i);
            box(p.x,p.y,w,h,active ? sf::Color{92,63,36} : sf::Color{33,27,24},
                active ? gold : hover==i ? cream : sf::Color{108,82,58});
            if (i<6) text(std::to_string(i+1),p.x+6,p.y+3,14,active ? gold : muted);
            if (!s.empty()) {
                Loot::icon(icons,s.kind,{p.x+w/2,p.y+h/2},open ? 4.6f : 3.5f);
                text(std::to_string(s.qty),p.x+w-21,p.y+h-21,14,cream);
            }
        }
        if (icons.getVertexCount()) out.draw(icons,sf::RenderStates(&Loot::sheet()));
        if (!notice.empty()) {
            box(484,open ? 780 : 720,232,31,{22,18,17,235});
            text(notice,497,open ? 785 : 725,16,gold);
        }
    }
};
