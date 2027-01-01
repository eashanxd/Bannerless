#pragma once

namespace Loot {
enum Kind { Berries, Apple, Stick, Stone, StoneAxe, StonePickaxe, StoneSpear, Campfire, StoneKnife, IronOre, Coal, IronIngot, Wood, Count };
inline constexpr const char* names[] = {"Berries", "Apple", "Stick", "Stone",
    "Stone axe", "Stone pickaxe", "Stone spear", "Campfire", "Stone knife", "Iron ore", "Coal", "Iron ingot", "Wood log"};
inline constexpr int nutrition[] = {12, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
inline constexpr int capacity[] = {32, 16, 64, 64, 1, 1, 1, 1, 1, 64, 64, 64, 64};
inline constexpr const char* category(int kind) {
    if(kind>=IronOre) return kind==Coal || kind==Wood ? "Fuel" : "Material";
    if (kind==Campfire) return "Camp equipment";
    if (kind==StoneSpear) return "Weapon";
    return kind>=StoneAxe ? "Tool" : "Material";
}
inline constexpr const char* notes[] = {
    "Foraged in woodland.", "Shaken from an oak.",
    "A dry fallen branch.", "A small loose rock.",
    "Chop logs and sticks.", "Mine rocky ground.", "Strike a tiger.",
    "Kindling and stones.", "Cut bushes for berries.",
    "Smelt into iron.", "Fuel for 3 ingots.", "Smelted iron.", "Fuel for 1 ingot."
};
}
