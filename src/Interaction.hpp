#pragma once
#include "Construction.hpp"
#include "Loot.hpp"
#include <string>

namespace Interaction {
enum Kind { None, Pickup, Door, Station, Oak, Pond, Well };
struct Target {
    Kind kind=None;
    Building::Cell cell{};
    std::string hint;
    bool drink() const { return kind==Pond || kind==Well; }
};

// The cursor wins. Otherwise offer the closest reachable item or structure.
inline Target choose(sf::Vector2f feet,sf::Vector2f cursor,const Building::Settlement& settlement,
                     const Construction::Layout& layout,const Loot::Drop* item,
                     bool oak,bool ready,bool pond) {
    using namespace Building;
    const auto aim=cell(cursor);
    Target best;
    float distance=145;
    if(item) {
        best={Pickup,cell(item->pos),std::string("Pick up ")+Loot::names[item->kind]};
        if((item->pos-cursor).length()<=16) return best;
        distance=(item->pos-feet).length();
    }
    auto here=cell(feet);
    for(int y=here.second-3;y<=here.second+3;++y)
        for(int x=here.first-3;x<=here.first+3;++x) {
            Cell c{x,y};
            float d=(center(c)-feet).length();
            if(d>144 || (aim!=c && d>=distance)) continue;
            Target t;
            auto gate=layout.barriers.find(c);
            auto station=settlement.objects.find(c);
            if(gate!=layout.barriers.end() && gate->second.id>=Construction::door)
                t={Door,c,gate->second.open?"Close door":"Open door"};
            else if(station!=settlement.objects.end()) {
                auto obj=station->second;
                if(obj.id==14) {
                    if(d>84) continue;
                    t={Well,c,{}};
                } else if(obj.id==1) t={Station,c,"Use furnace"};
                else if(obj.id==0) t={Station,c,"Craft at table"};
                else {
                    const char* action=(obj.id==12 || obj.id==13) ?
                        (obj.active?"Close ":"Open ") : (obj.active?"Deactivate ":"Activate ");
                    t={Station,c,std::string(action)+plans[obj.id].name};
                }
            } else continue;
            if(c==aim) return t;
            best=t;
            distance=d;
        }
    if(oak) return {Oak,aim,ready?"Hit oak":"No apples yet"};
    if(pond) return {Pond,aim,{}};
    return best;
}
}
