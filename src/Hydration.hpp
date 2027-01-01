#pragma once
#include <algorithm>

class Hydration {
    double level=100, drySeconds=0, held=0;
    static constexpr double duration=2.0;
public:
    enum class Source { Pond, Well };
    static constexpr int pondLoss=15, wellGain=35;
    float value() const { return static_cast<float>(level); }
    bool canSprint() const { return level>10; }
    float recovery() const { return level<=25 ? 0.5f : 1.f; }
    float progress() const { return static_cast<float>(held/duration); }

    int tick(double dt,bool moving,bool running) {
        const double rate=running ? 0.40 : moving ? 0.20 : 0.10;
        const double remaining=level/rate;
        level=std::max(0.0,level-rate*dt);
        drySeconds+=std::max(0.0,dt-remaining);
        const int seconds=static_cast<int>(drySeconds+1e-8);
        drySeconds=std::max(0.0,drySeconds-seconds);
        return seconds*2;
    }
    bool drink(double dt,bool validHold,Source source) {
        if (!validHold || (source==Source::Well ? level>=100 : level<=0)) { held=0; return false; }
        held+=dt;
        if (held+1e-7<duration) return false;
        level=std::clamp(level+(source==Source::Well ? wellGain : -pondLoss),0.0,100.0);
        held=0;
        if (source==Source::Well) drySeconds=0;
        return true;
    }
};
