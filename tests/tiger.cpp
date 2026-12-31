#include "../src/Tiger.hpp"
#include <cassert>
int main(){
    auto dry=[](auto,auto){return true;};
    Tiger t;
    t.active=true;
    sf::Vector2f p{130,0};
    t.update(.01f,p,true,dry);
    assert(t.state==Tiger::Idle);
    t.update(.01f,p,false,dry);
    assert(t.state==Tiger::Crouch);
    auto dodge=t, blocked=t;
    int damage=0;
    for(int i=0;i<150;++i){
        damage+=t.update(.01f,p,false,dry);
        assert(!dodge.update(.01f,{130,85},false,dry));
        assert(!blocked.update(.01f,p,false,[](auto,auto b){return b.x<60;}));
    }
    assert(damage==20 && t.state==Tiger::Recover);
    assert(blocked.pos.x<60 && (dodge.pos-p).length()<1);
    Tiger rare;
    auto grass=[](auto){return false;};
    auto forest=[](auto){return true;};
    int found=0;
    for(unsigned seed=0;seed<200;++seed){
        rare={};
        rare.populate(1,{},seed,grass,dry);
        assert(!rare.active);
        rare.populate(1,{},seed,forest,dry);
        Tiger repeat;
        repeat.populate(1,{},seed,forest,dry);
        assert(rare.active==repeat.active && rare.home==repeat.home);
        found+=rare.active;
    }
    assert(found>0 && found<100);
    Tiger guard;
    guard.active=true;
    guard.update(.05f,{193,0},false,dry);
    assert(guard.state==Tiger::Idle);
    guard.update(.05f,{180,0},false,dry);
    assert(guard.state==Tiger::Chase);
    guard.pos={180,0};
    guard.update(.05f,{241,0},false,dry);
    assert(guard.state==Tiger::Idle && guard.pos.x==180);
}
