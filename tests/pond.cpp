#include "../src/Hydration.hpp"
#include <cassert>
int main() {
    using S=Hydration::Source;
    Hydration h;
    assert(!h.drink(1.9,true,S::Pond));
    assert(!h.drink(0,false,S::Pond));
    assert(!h.drink(1,true,S::Pond));
    assert(h.value()==100);
    assert(h.drink(1,true,S::Pond) && h.value()==85);
    assert(h.drink(2,true,S::Well) && h.value()==100);
    assert(!h.drink(2,true,S::Well));
    for(int i=0;i<7;i++) assert(h.drink(2,true,S::Pond));
    assert(h.value()==0 && !h.canSprint());
    assert(h.tick(.6,false,false)==0);
    assert(!h.drink(2,true,S::Pond));
    assert(h.tick(.4,false,false)==2);
    assert(h.drink(2,true,S::Well) && h.value()==35 && h.canSprint());
}
