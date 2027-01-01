#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <random>

struct Tiger {
    enum State { Idle, Chase, Crouch, Leap, Recover };
    State state = Idle;
    sf::Vector2f pos{}, target{}, home{};
    bool active{}, left{};
    float elapsed{}, search{}, stride{};
    static constexpr float windup=.58f, flight=.36f, cooldown=1.65f;

    int health=3;
    bool strike() {
        if(--health<=0) {
            *this=Tiger{};
            search=60.f;
            return true;
        }
        if(state!=Recover) { enter(Recover); elapsed=cooldown-.45f; }
        return false;
    }
    void enter(State next) { state=next; elapsed=0; }

    static constexpr float tile=48.f, territory=5*tile;
    // One stable roll per chunk. Revisiting or waiting cannot reroll it.
    template<class Forest, class Clear>
    void populate(float dt, sf::Vector2f feet, unsigned seed, Forest forest, Clear clear) {
        if (active && (feet-home).length()>1600.f) *this=Tiger{};
        if (active) return;
        search-=dt;
        if (search>0) return;
        search=.75f;
        int cx=int(std::floor(feet.x/(16*tile)));
        int cy=int(std::floor(feet.y/(16*tile)));
        for (int y=cy-1;y<=cy+1;++y)
            for (int x=cx-1;x<=cx+1;++x) {
                std::seed_seq key{seed,unsigned(x),unsigned(y),719u};
                std::minstd_rand rng(key);
                if (rng()%20!=0) continue;
                int start=rng()%256;
                for (int i=0;i<256;++i) {
                    int n=(start+i*73)%256;
                    sf::Vector2f p{(16*x+n%16+.5f)*tile,(16*y+n/16+.5f)*tile};
                    if (!forest(p) || !clear(p,p)) continue;
                    if ((feet-p).length()<=1400) {
                        active=true;
                        home=pos=p;
                        return;
                    }
                    break;
                }
            }
    }

    template<class Clear>
    int update(float dt, sf::Vector2f feet, bool hidden, Clear clear) {
        if (!active) return 0;
        dt=std::clamp(dt,0.f,.05f);
        if (state==Crouch && (hidden || (feet-pos).length()>4*tile ||
                              (feet-home).length()>territory)) {
            enter(Idle);
            return 0;
        }
        elapsed+=dt;
        auto delta=feet-pos;
        float distance=delta.length();
        if (state==Recover) {
            if (elapsed>=cooldown) enter(Idle);
            return 0;
        }
        if (state==Crouch) {
            if (elapsed>=windup) enter(Leap);
            return 0;
        }
        if (state==Leap) {
            float remaining=flight-elapsed+dt;
            auto next=pos+(target-pos)*std::min(1.f,dt/remaining);
            if (!clear(pos,next)) { enter(Recover); return 0; }
            pos=next;
            if (elapsed>=flight) {
                enter(Recover);
                return !hidden && (feet-home).length()<=territory && (feet-pos).length()<=42 && clear(pos,feet) ? 20 : 0;
            }
            return 0;
        }
        if (hidden || distance>4*tile || (feet-home).length()>territory) { enter(Idle); return 0; }
        left=delta.x<0;
        if (distance<=150 && clear(pos,feet)) {
            target=feet;
            enter(Crouch);
            return 0;
        }
        if (distance<1) return 0;
        auto step=delta*(185.f*dt/distance);
        for (float a : {0.f,45.f,-45.f,90.f,-90.f}) {
            auto next=pos+step.rotatedBy(sf::degrees(a));
            if ((next-home).length()<=territory && clear(pos,next)) {
                pos=next;
                stride+=dt;
                state=Chase;
                return 0;
            }
        }
        enter(Idle);
        return 0;
    }
    void draw(sf::RenderTarget&) const;
};
