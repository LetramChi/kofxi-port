#pragma once
#include "dream/runtime/system.h"
#include "dream/runtime/holly/sysblock.h"

// Real runtime devices in RESET state, not captured hardware. The fixture owns
// them for one directed run; it does not install AW/BIOS/audio/renderer stubs.
struct EventHollyFixture {
    dream::sh4::Dmac dmac;
    dream::pvr::Core pvr;
    dream::holly::SysBlock bus;
    explicit EventHollyFixture(dream::System& system)
        :dmac(system.memory),pvr(system.sched,system.holly,system.spg,system.memory),
         bus(dmac,system.holly,system.memory,pvr) {
        auto& m=system.memory;
        m.map_p4(dream::sh4::Dmac::kBase,dream::sh4::Dmac::kEnd,&dmac);
        m.map_mmio(dream::holly::SysBlock::kBase,dream::holly::SysBlock::kEnd,&bus);
        m.map_mmio(dream::pvr::Core::kRegBase,dream::pvr::Core::kRegEnd,&pvr);
        m.map_mmio(dream::pvr::Core::kFifoBase,dream::pvr::Core::kFifoEnd,&pvr);
    }
};
