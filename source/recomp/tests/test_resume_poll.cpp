#include <doctest.h>
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/sh4/abi.h"

TEST_CASE("interrupt on a translated resume saves the continuation, not the prologue") {
    struct Poll { unsigned pc; };
    struct Interrupt : dream::sh4::Hooks {
        void on_poll(dream::sh4::Ctx& c, dream::Memory&) override { throw Poll{c.pc}; }
        void on_trapa(dream::sh4::Ctx&, dream::Memory&, std::uint32_t) override { FAIL("unexpected trap"); }
        void on_rte(dream::sh4::Ctx&, dream::Memory&) override { FAIL("unexpected rte"); }
        void on_untranslated(dream::sh4::Ctx&, dream::Memory&, std::uint32_t) override { FAIL("missing translation"); }
        ~Interrupt() override { dream::sh4::set_hooks(nullptr); }
    } irq;
    struct { dream::sh4::Ctx ctx; dream::mem::DcMemory memory; } sys;
    dream::sh4::set_hooks(&irq);
    sys.ctx.r[15] = 0x8C00F000;
    sys.ctx.r[0] = 10;
    sys.ctx.next_event = 0;
    bool polled = false;
    try {
        dream::sh4::resume_at(sys.ctx, sys.memory, 0x8C010008);
    } catch (const Poll& p) {
        polled = true;
        CHECK(p.pc == 0x8C010008);
    }
    REQUIRE(polled);
    CHECK(sys.ctx.r[15] == 0x8C00F000);
    sys.ctx.next_event = ~std::uint64_t{0};
    dream::sh4::resume_at(sys.ctx, sys.memory, 0x8C010008);
    CHECK(sys.ctx.r[0] == 11);
    CHECK(sys.ctx.r[15] == 0x8C00F000);
}
