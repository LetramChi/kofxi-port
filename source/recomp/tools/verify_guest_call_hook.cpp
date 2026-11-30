#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
#include <cstdio>
#include <stdexcept>

int main() try {
    dream::BareMemory memory;
    dream::sh4::Ctx c{};
    c.pr = 0x8C00F000u; c.r[15] = 0x8C001000u;
    constexpr std::uint32_t target = 0x8C900100u;
    const auto leaf = +[](dream::sh4::Ctx& x, dream::Memory&) { ++x.r[0]; };
    const auto override_leaf = +[](dream::sh4::Ctx& x, dream::Memory&) { x.r[0] += 10u; };
    const dream::sh4::FunctionEntry entry{target, leaf};
    dream::sh4::register_functions(&entry, 1);
    unsigned observations = 0, returns = 0;
    dream::sh4::guest_call_hook = [&](auto& x, auto&, auto address) {
        if (address != target || x.r[0] != (observations == 0 ? 0u : observations == 1 ? 1u : 2u))
            throw std::runtime_error("wrong hook target or ordering");
        ++observations;
    };
    dream::sh4::guest_call_return_hook = [&](auto& x, auto&, auto address, auto caller, auto ret) {
        const auto expected_r0 = returns == 0 ? 1u : returns == 1 ? 2u : 12u;
        if (address != target || caller != 0x8C001234u || ret != 0x8C005678u || x.r[0] != expected_r0)
            throw std::runtime_error("wrong return-hook target, context, or ordering");
        ++returns;
    };
    c.pc = 0x8C001234u; c.pr = 0x8C005678u;
    dream::sh4::call_guest_direct(c, memory, target, leaf);
    dream::sh4::call_guest_indirect(c, memory, target);
    dream::sh4::set_function_overrides({{target, override_leaf}});
    dream::sh4::call_guest_indirect(c, memory, target);
    if (observations != 3 || returns != 3 || c.r[0] != 12u)
        throw std::runtime_error("missing or duplicate call/return observation");
    dream::sh4::guest_call_hook = {};
    dream::sh4::guest_call_return_hook = {};
    dream::sh4::call_guest_indirect(c, memory, target);
    if (observations != 3 || returns != 3 || c.r[0] != 22u)
        throw std::runtime_error("disabled hooks changed dispatch");
    std::puts("PASS: direct, indirect and overridden indirect calls observed before/after callee; disabled hooks retain dispatch");
} catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
}
