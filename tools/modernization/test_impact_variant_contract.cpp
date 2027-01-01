// GPL-3.0-or-later. Isolated contract; real onset/capture/composition still pending.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "impact_variant_contract.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace openfodder::impact_variant_contract;
int main() {
    unsigned cases=0, counts[2]={0,0};
    std::vector<unsigned> reference;
    for(unsigned cadence:{0u,1u,5u}) {
        std::vector<unsigned> selected;
        for(unsigned event=0;event<256;++event) {
            const Birth birth{uint16_t(event*8),uint16_t(event%5),uint16_t(30+event%12),
                              int16_t(120+event%7),int16_t(80+event%11)};
            const auto emission=create(birth);
            assert(consistent(emission));++cases;
            selected.push_back(unsigned(emission.variant));
            if(!cadence)++counts[unsigned(emission.variant)];
            for(unsigned frame=0;frame<4;++frame)for(unsigned repeat=0;repeat<cadence;++repeat) {
                // Render variables are deliberately absent from the selector.
                assert(consistent(emission) && choose(birth)==emission.variant);++cases;
            }
            auto invalid=emission;invalid.variant=emission.variant==Variant::A?Variant::B:Variant::A;
            assert(!consistent(invalid));++cases;
            invalid=emission;invalid.variant=Variant(2);assert(!consistent(invalid));++cases;
            invalid=emission;clear(invalid);assert(!consistent(invalid));++cases;
        }
        if(reference.empty())reference=selected;
        else {assert(reference==selected);++cases;}
    }
    // Both cycles must be represented across a reproducible birth corpus.
    assert(counts[0]>64 && counts[1]>64);++cases;
    for(unsigned tick:{0u,65535u})for(unsigned slot:{0u,65535u})
    for(int position:{-32768,-1,0,32767}) {
        const auto e=create({uint16_t(tick),uint16_t(slot),uint16_t(slot),int16_t(position),int16_t(position)});
        assert(consistent(e) && create(e.birth).variant==e.variant);++cases;
    }
    std::printf("PASS isolated impact variant contract: %u checks, 256 births A=%u B=%u; frozen four-frame choice, identical0/1/5, extrema; NOT engine integration\n",cases,counts[0],counts[1]);
}
