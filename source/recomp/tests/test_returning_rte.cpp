#include <doctest.h>

#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/sh4/ops.h"

namespace {
using dream::sh4::Ctx;
using dream::Memory;

void context_return(Ctx& c, Memory& m) {
    c.ssr = dream::sh4::read_sr(c);
    c.spc = c.pr;
    if (!dream::sh4::rte(c, m))
        dream::sh4::nonlocal_return(c, m, c.pc);
    ++c.r[0];
}
void tail_context_return(Ctx& c, Memory& m) {
    dream::sh4::call_direct(c, m, 0x8c001010u, context_return);
}
void different_stack(Ctx& c, Memory& m) { c.r[15] += 4; context_return(c, m); }
void different_task(Ctx& c, Memory& m) { c.gbr += 4; context_return(c, m); }
void different_pc(Ctx& c, Memory& m) {
    c.pr += 4;
    context_return(c, m);
}
void different_context(Ctx& c, Memory& m) {
    Ctx other = c;
    context_return(other, m);
}
void return_to_outer(Ctx& c, Memory& m) { c.pr -= 4; context_return(c, m); }
void nested_call(Ctx& c, Memory& m) {
    c.pr += 4;
    dream::sh4::call_guest_direct(c, m, 0x8c001020u, return_to_outer);
}
}

TEST_CASE("RTE returns normally through a guest call and its tail jump") {
    dream::mem::DcMemory memory;
    Ctx c{};
    c.pr = 0x8c001004u;
    c.r[15] = 0x8c00ff00u;
    c.gbr = 0x8c020000u;
    dream::sh4::set_hooks(nullptr);
    dream::sh4::set_function_overrides({});
    dream::sh4::call_guest_direct(c, memory, 0x8c001000u, tail_context_return);
    CHECK(c.r[0] == 1);
    CHECK(c.pc == 0x8c001004u);
    CHECK(c.next_event == ~std::uint64_t{0});
    // The native continuation is only valid while the guest call is on the host stack.
    CHECK_FALSE(dream::sh4::rte(c, memory));
}

TEST_CASE("RTE keeps non-local transfers for a different PC, stack or task") {
    dream::mem::DcMemory memory;
    dream::sh4::set_hooks(nullptr);
    dream::sh4::set_function_overrides({});
    for (auto fn : {different_pc, different_stack, different_task, different_context, nested_call}) {
        Ctx c{};
        c.pr = 0x8c001004u;
        c.r[15] = 0x8c00ff00u;
        c.gbr = 0x8c020000u;
        CHECK_THROWS_AS(dream::sh4::call_guest_direct(c, memory, 0x8c001000u, fn),
                        dream::sh4::NonLocalReturn);
        CHECK(c.r[0] == 0);
        // Unwinding clears the abandoned continuation, too.
        CHECK_FALSE(dream::sh4::rte(c, memory));
    }
}

TEST_CASE("RTE can return through an indirect guest call") {
    dream::mem::DcMemory memory;
    Ctx c{};
    c.pr = 0x8c001004u;
    c.r[15] = 0x8c00ff00u;
    dream::sh4::set_hooks(nullptr);
    dream::sh4::set_function_overrides({{0x8c001000u, tail_context_return}});
    dream::sh4::call_guest_indirect(c, memory, 0x8c001000u);
    dream::sh4::set_function_overrides({});
    CHECK(c.r[0] == 1);
    CHECK(c.next_event == ~std::uint64_t{0});
}
