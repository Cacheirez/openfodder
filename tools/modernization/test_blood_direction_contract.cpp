// GPL-3.0-or-later. Isolated contract checks; no game/RNG/SDL or generated assets.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <initializer_list>
#include <cassert>
#include <cstdio>
#include "blood_direction_contract.hpp"
using namespace openfodder::blood_direction_contract;
int main(){
    unsigned cases=0,counts[2]={0,0};
    for(unsigned event=0;event<128;++event){
        Birth birth{uint16_t(event*8),4,uint16_t(30+event%12),120,80};
        const auto emission=create(birth);assert(emission.valid);
        ++counts[unsigned(emission.direction)];
        // The same birth survives all native frames and arbitrary repeats.
        for(unsigned cadence:{0u,1u,3u,5u})for(unsigned frame=0;frame<4;++frame)
            for(unsigned repeat=0;repeat<=cadence;++repeat){
                assert(create(birth).direction==emission.direction);++cases;
            }
        auto recycled=emission;clear(recycled);assert(!recycled.valid);++cases;
    }
    assert(counts[0]>16 && counts[1]>16);++cases;
    for(unsigned density:{8u,12u})for(int x:{-32768,-12,-1,0,30,340,32767})
    for(int y:{-32768,-4,0,40,230,32767}){
        const auto right=paint(Direction::Right),left=paint(Direction::Left);
        assert(valid(right,Direction::Right,density) && valid(left,Direction::Left,density));
        const auto a=root(int16_t(x),int16_t(y),right,density),b=root(int16_t(x),int16_t(y),left,density);
        assert(a.x==b.x && a.y==b.y);++cases;
        // The origin is recomputed from native camera/height before painting.
        for(int camera:{-200,200})for(int height:{0,3}){
            const auto movedA=root(int16_t(x-camera),int16_t(y-height),right,density);
            const auto movedB=root(int16_t(x-camera),int16_t(y-height),left,density);
            assert(movedA.x==movedB.x && movedA.y==movedB.y);++cases;
        }
        for(auto direction:{Direction::Right,Direction::Left}){
            const auto r=clip(footprint(int16_t(x),int16_t(y),paint(direction),density),352*density,232*density);
            assert(r.left>=0 && r.top>=0 && r.right<=352*density && r.bottom<=232*density);
            assert(r.left<=r.right && r.top<=r.bottom);++cases;
        }
    }
    for(auto direction:{Direction::Right,Direction::Left}){
        const auto p=paint(direction);assert(!valid(p,direction,1));++cases;
        auto bad=p;bad.offsetX+=1;assert(!valid(bad,direction,12));++cases;
        bad=p;bad.offsetY=1;assert(!valid(bad,direction,12));++cases;
        bad=p;bad.width=32;assert(!valid(bad,direction,12));++cases;
    }
    assert(!valid(paint(Direction::Right),Direction(2),12));++cases;
    const auto fixed=root(100,40,paint(Direction::Left),12);
    assert(fixed.x==1236 && fixed.y==552);++cases;
    const auto edge=clip(footprint(5,4,paint(Direction::Left),12),352*12,232*12);
    assert(edge.left==0 && edge.top==48 && edge.right==132 && edge.bottom==120);++cases;
    std::printf("PASS isolated blood direction contract: %u checks; births right=%u left=%u; fixed emission, shared root, 8x/12x signed clipping; NOT engine integration\n",cases,counts[0],counts[1]);
}
