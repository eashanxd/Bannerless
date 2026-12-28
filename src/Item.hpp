#pragma once

namespace Loot {
enum Kind { Berries, Apple, Stick, Stone, Count };
inline constexpr const char* names[] = {"Berries", "Apple", "Stick", "Stone"};
inline constexpr int nutrition[] = {12, 22, 0, 0};
inline constexpr int capacity[] = {32, 16, 64, 64};
inline constexpr const char* notes[] = {
    "Foraged in woodland.", "Found near oak trees.",
    "Dry wood for crafting.", "A crafting material."
};
}
