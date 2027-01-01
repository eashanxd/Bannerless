#pragma once
#include "Inventory.hpp"

namespace Crafting {
struct Recipe {
    Loot::Kind output;
    int sticks, stones;
    const char* description;
};
inline constexpr std::array<Recipe,4> recipes{{
    {Loot::StoneAxe, 2,3,"3 chops yield 4 sticks and 1 wood log."},
    {Loot::StonePickaxe, 2,4,"Ore appears on cracked or mossy stone."},
    {Loot::StoneSpear, 3,2,"Interrupt a pounce. Three hits defeat a tiger."},

    {Loot::StoneKnife, 1,2,"Clear a bush to gather a berry."}
}};
enum class Status { Ready, Missing, Full };

inline int total(const Loot::Bag& bag, int kind) {
    int n=0;
    for (const auto& slot:bag.slots)
        if (slot.kind==kind) n+=slot.qty;
    return n;
}

// Consume small stacks first so a full bag can free a slot for the result.
inline bool consume(Loot::Bag& bag, int kind, int amount) {
    while (amount>0) {
        Loot::Stack* smallest=nullptr;
        for (auto& s:bag.slots)
            if (s.kind==kind && (!smallest || s.qty<smallest->qty)) smallest=&s;
        if (!smallest) return false;
        smallest->removeOne();
        --amount;
    }
    return true;
}
inline Status prepare(const Loot::Bag& bag,const Recipe& recipe,Loot::Bag& result) {
    result=bag;
    if (!consume(result,Loot::Stick,recipe.sticks) ||
        !consume(result,Loot::Stone,recipe.stones)) return Status::Missing;
    return result.add(recipe.output) ? Status::Ready : Status::Full;
}
inline Status craft(Loot::Bag& bag,const Recipe& recipe) {
    Loot::Bag next;
    const auto status=prepare(bag,recipe,next);
    if (status==Status::Ready) bag=next;
    return status;
}
}
