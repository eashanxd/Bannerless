#pragma once
#include "Building.hpp"
#include "Loot.hpp"

struct FurnaceUI {
    Building::Object* station=nullptr;
    std::string message;
    static sf::FloatRect wood() { return {{190,476},{381,66}}; }
    static sf::FloatRect coal() { return {{190,554},{381,66}}; }
    static sf::FloatRect collect() { return {{644,552},{349,68}}; }
    static sf::FloatRect close() { return {{816,154},{177,42}}; }
    void click(Loot::Bag& bag,sf::Vector2f p) {
        auto& f=station->furnace;
        if(collect().contains(p)) {
            int n=f.collect(bag);
            message=n?"Collected "+std::to_string(n)+" iron ingot(s)":f.output?"Inventory full":"No ingots ready";
        } else if(wood().contains(p) || (!f.heat && coal().contains(p))) {
            message=f.start(bag,wood().contains(p)?Loot::Wood:Loot::Coal);
            station->active=f.busy();
        }
    }
    template<class Box,class Text>
    void draw(sf::RenderTarget& out,const Loot::Bag& bag,sf::Vector2f mouse,Box box,Text text) const {
        const auto& f=station->furnace;
        const sf::Color gold{249,193,99},cream{247,233,204},muted{202,180,149},dark{32,25,22},edge{115,81,53};
        auto button=[&](sf::FloatRect r,std::string name,bool enabled) {
            auto p=r.position;
            bool hover=r.contains(mouse)&&enabled;
            box(p.x,p.y,r.size.x,r.size.y,hover?sf::Color{97,62,32}:dark,enabled?gold:edge);
            text(name,p.x+17,p.y+r.size.y/2-12,17,enabled?cream:muted);
        };
        text("IRON FURNACE",190,159,28,gold);
        button(close(),"[E / Esc] Close",true);
        box(190,208,803,2,edge);
        text("1 iron ore makes 1 ingot in 5 seconds. The furnace runs while you explore.",190,226,17,cream);
        sf::VertexArray icons(sf::PrimitiveType::Triangles);
        int kinds[]={Loot::IronOre,Loot::Wood,Loot::Coal,Loot::IronIngot};
        for(int i=0;i<4;++i) {
            float x=190.f+i*203;
            box(x,270,194,81,dark,edge);
            Loot::icon(icons,kinds[i],{x+36,310},5.f);
            text(Loot::names[kinds[i]],x+73,282,17,cream);
            text("Bag "+std::to_string(Crafting::total(bag,kinds[i])),x+73,309,16,gold);
        }
        out.draw(icons,sf::RenderStates(&Loot::sheet()));
        text("FUEL",190,377,17,gold);
        text("Each log fuels 1 ingot. Coal fuels 3.",190,408,17,cream);
        text("Stored heat: "+std::to_string(f.heat)+" more smelts",190,436,16,muted);
        button(wood(),f.heat?"Smelt using stored heat":"Smelt with 1 wood log",!f.busy());
        if(!f.heat) button(coal(),"Smelt with 1 coal",!f.busy());
        else text("Stored heat is used first.",190,575,16,muted);
        Building::draw(out,*station,{707,431},sf::Color::White,6.f);
        text(f.busy()?"Smelting...":"Idle",780,391,20,cream);
        text("Ready: "+std::to_string(f.output),780,430,18,gold);
        box(644,497,349,14,dark);
        if(f.busy()) box(644,497,349*(1-f.remaining/Furnace::seconds),14,{244,127,49});
        button(collect(),"Collect iron ingots",f.output>0);
        box(190,651,803,2,edge);
        text(f.busy()?"The furnace is burning. You can close this menu.":
            f.output?"Collect your ingots or start another smelt.":"Select a fuel to start smelting.",190,675,17,cream);
        if(!message.empty() && message!="Smelting iron") text(message,190,707,17,gold);
    }
};
