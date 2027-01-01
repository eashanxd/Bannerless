#include "../src/Interaction.hpp"
#include <cassert>
int main() {
    using namespace Interaction;
    Building::Settlement s;
    Construction::Layout l;
    Loot::Drop stick{{38,24},Loot::Stick};
    auto pick=[&](int x,const Loot::Drop* item=nullptr,bool oak=false,bool pond=false) {
        return choose({24,24},{float(x),24},s,l,item,oak,true,pond);
    };
    assert(pick(300).kind==None);
    s.objects[{1,0}]={0};
    assert(pick(300).kind==Station);
    assert(pick(300,&stick).kind==Pickup);
    assert(pick(72,&stick).kind==Station);
    l.barriers[{2,0}]={28};
    assert(pick(120,&stick).hint=="Open door");
    l.barriers[{2,0}].open=true;
    assert(pick(120).hint=="Close door");
    assert(pick(300,&stick,true).kind==Oak);
    assert(pick(300,&stick,false,true).kind==Pond);
    s.objects[{1,0}]={14};
    assert(pick(72).kind==Well);
    s.objects.clear();
    l.barriers.clear();
    s.objects[{2,0}]={14};
    assert(pick(120).kind==None);
    s.objects[{4,0}]={0};
    assert(pick(216).kind==None);
}
