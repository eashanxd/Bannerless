#pragma once
#include "Item.hpp"
#include <array>
#include <algorithm>

namespace Loot {
struct Stack {
    int kind = Count;
    int qty = 0;
    bool empty() const { return qty == 0; }
    void removeOne() {
        if (qty && --qty == 0) kind = Count;
    }
};

struct Bag {
    static constexpr int bar = 6, size = bar + 24;
    std::array<Stack, size> slots{};
    int selected = 0;

    bool edible(int i) const {
        return i >= 0 && i < size && !slots[i].empty() && nutrition[slots[i].kind] > 0;
    }
    int food() const {
        if (edible(selected)) return selected;
        for (int i=0; i<size; ++i)
            if (edible(i)) return i;
        return -1;
    }
    bool add(int kind) {
        if (kind < 0 || kind >= Count) return false;
        for (auto& s : slots)
            if (s.kind == kind && s.qty < capacity[kind]) {
                ++s.qty;
                return true;
            }
        for (auto& s : slots)
            if (s.empty()) {
                s = {kind, 1};
                return true;
            }
        return false;
    }
    // Merge matching stacks without discarding overflow, otherwise swap.
    void move(int from, int to) {
        if (from == to || slots[from].empty()) return;
        auto& a = slots[from];
        auto& b = slots[to];
        if (a.kind != b.kind) {
            std::swap(a,b);
            return;
        }
        const int n = std::min(a.qty, capacity[b.kind] - b.qty);
        b.qty += n;
        a.qty -= n;
        if (a.empty()) a = {};
    }
    void transfer(int from) {
        const int first = from < bar ? bar : 0;
        const int end = from < bar ? size : bar;
        for (int i=first; i<end && !slots[from].empty(); ++i)
            if (slots[i].kind == slots[from].kind) move(from,i);
        for (int i=first; i<end && !slots[from].empty(); ++i)
            if (slots[i].empty()) move(from,i);
    }
};
}
