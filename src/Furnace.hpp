#pragma once
#include "Crafting.hpp"
#include <algorithm>

struct Furnace {
    static constexpr float seconds=5.f;
    float remaining=0;
    int heat=0, output=0;
    bool busy() const { return remaining>0; }
    bool empty() const { return !busy() && !output && !heat; }

    // Each fuel choice starts one batch. Spare coal heat belongs to this furnace.
    const char* start(Loot::Bag& bag,Loot::Kind fuel) {
        if(busy()) return "Already smelting";
        if(output>=64) return "Collect ingots first";
        auto next=bag;
        if(!Crafting::consume(next,Loot::IronOre,1)) return "Need iron ore";
        if(!heat) {
            if(fuel!=Loot::Wood && fuel!=Loot::Coal) return "Select fuel";
            if(!Crafting::consume(next,fuel,1)) return fuel==Loot::Wood?"Need a wood log":"Need coal";
            heat=fuel==Loot::Coal?3:1;
        }
        --heat;
        bag=next;
        remaining=seconds;
        return "Smelting iron";
    }
    void tick(float dt) {
        if(!busy() || dt<=0) return;
        remaining=std::max(0.f,remaining-dt);
        if(!busy()) ++output;
    }
    int collect(Loot::Bag& bag) {
        int n=0;
        while(output && bag.add(Loot::IronIngot)) { --output; ++n; }
        return n;
    }
};
