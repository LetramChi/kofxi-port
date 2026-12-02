#include <doctest.h>
#include <stdexcept>

#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/sh4/abi.h"

namespace {
void translated(dream::sh4::Ctx& ctx, dream::Memory&) { ctx.r[0] = 0x11112222u; }
void manual(dream::sh4::Ctx& ctx, dream::Memory&) { ctx.r[0] = 0x33334444u; }
}  // namespace

TEST_CASE("manual C override wins at direct calls and matches guest aliases") {
    using namespace dream::sh4;
    dream::sh4::Ctx ctx{};
    dream::mem::DcMemory memory;
    set_function_overrides({{0x0C001234u, manual}});
    call_direct(ctx, memory, 0x8C001234u, translated);
    CHECK(ctx.r[0] == 0x33334444u);

    set_function_overrides({});
    call_direct(ctx, memory, 0x8C001234u, translated);
    CHECK(ctx.r[0] == 0x11112222u);
}

TEST_CASE("manual C override wins at indirect calls") {
    using namespace dream::sh4;
    dream::sh4::Ctx ctx{};
    dream::mem::DcMemory memory;
    set_function_overrides({{0x0C001234u, manual}});
    call_indirect(ctx, memory, 0x8C001234u);
    CHECK(ctx.r[0] == 0x33334444u);
    set_function_overrides({});
}

TEST_CASE("manual C override rejects duplicate physical guest addresses") {
    using namespace dream::sh4;
    CHECK_THROWS_AS(set_function_overrides({{0x8C001234u, manual},
                                            {0x0C001234u, translated}}),
                    std::invalid_argument);
    set_function_overrides({});
}
