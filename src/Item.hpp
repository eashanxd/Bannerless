#pragma once

namespace Loot {
enum Kind { Berries, Apple, Stick, Stone, StoneAxe, StonePickaxe, StoneSpear, Campfire, StoneKnife, Count };
inline constexpr const char* names[] = {"Berries", "Apple", "Stick", "Stone",
    "Stone axe", "Stone pickaxe", "Stone spear", "Campfire", "Stone knife"};
inline constexpr int nutrition[] = {12, 22, 0, 0, 0, 0, 0, 0, 0};
inline constexpr int capacity[] = {32, 16, 64, 64, 1, 1, 1, 1, 1};
inline constexpr const char* category(int kind) {
    if (kind==Campfire) return "Camp equipment";
    if (kind==StoneSpear || kind==StoneKnife) return "Weapon";
    return kind>=StoneAxe ? "Tool" : "Material";
}
inline constexpr const char* notes[] = {
    "Foraged in woodland.", "Found near oak trees.",
    "Dry wood for crafting.", "A crafting material.",
    "A bound stone head.", "A pointed stone tool.", "A sharp hunting spear.",
    "Kindling and stones.", "A small flint blade."
};
}
