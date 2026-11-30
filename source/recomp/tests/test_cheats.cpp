#include <doctest.h>

#include <cstdlib>

#include "kofxi_cheats.h"
#include "dream/runtime/memory.h"

#ifdef _WIN32
#define setenv(name, value, overwrite) _putenv_s(name, value)
#define unsetenv(name) _putenv_s(name, "")
#endif

namespace {
struct QuietCheats {
    QuietCheats() { setenv("KOFXI_CHEATS_QUIET", "1", 1); }
} g_quiet_cheats;
}  // namespace

TEST_CASE("cheats are off by default and set_cheats is a plain copy") {
    kofxi::set_cheats({});
    CHECK_FALSE(kofxi::cheats_active());

    kofxi::CheatOptions options;
    options.health[0] = true;
    options.super[1] = true;
    options.tag[0] = true;
    options.p2_ko = true;
    kofxi::set_cheats(options);
    CHECK(kofxi::cheats_active());
    CHECK(kofxi::cheats().health[0]);
    CHECK_FALSE(kofxi::cheats().health[1]);
    CHECK(kofxi::cheats().super[1]);
    CHECK(kofxi::cheats().tag[0]);
    CHECK(kofxi::cheats().p2_ko);
    kofxi::set_cheats({});
}

TEST_CASE("KOFXI_CHEATS parses the documented tokens") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "health1,super2,tag1,ko2", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().health[0]);
    CHECK_FALSE(kofxi::cheats().health[1]);
    CHECK(kofxi::cheats().super[1]);
    CHECK(kofxi::cheats().tag[0]);
    CHECK(kofxi::cheats().p2_ko);
    unsetenv("KOFXI_CHEATS");

    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "all", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().health[0]);
    CHECK(kofxi::cheats().health[1]);
    CHECK(kofxi::cheats().super[0]);
    CHECK(kofxi::cheats().super[1]);
    CHECK(kofxi::cheats().tag[0]);
    CHECK(kofxi::cheats().tag[1]);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("unlock_bosses is its own token, off by default and not part of 'all'") {
    kofxi::set_cheats({});
    CHECK_FALSE(kofxi::cheats().unlock_bosses);

    setenv("KOFXI_CHEATS", "all", 1);
    kofxi::parse_cheats_env();
    CHECK_FALSE(kofxi::cheats().unlock_bosses);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});

    setenv("KOFXI_CHEATS", "unlock", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().unlock_bosses);
    CHECK(kofxi::cheats_active());
    CHECK_FALSE(kofxi::cheats().health[0]);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
    CHECK_FALSE(kofxi::cheats_active());
}

TEST_CASE("one hit kill tokens ko1, ko2 and ko map to P1, P2 and BOTH") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "ko1", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().p1_ko);
    CHECK_FALSE(kofxi::cheats().p2_ko);
    unsetenv("KOFXI_CHEATS");

    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "ko", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().p1_ko);
    CHECK(kofxi::cheats().p2_ko);
    unsetenv("KOFXI_CHEATS");

    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "all", 1);
    kofxi::parse_cheats_env();
    CHECK_FALSE(kofxi::cheats().p1_ko);
    CHECK_FALSE(kofxi::cheats().p2_ko);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("damage1 tokens select a bounded P1 damage multiplier") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "damage1", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().damage1_multiplier == 8u);
    CHECK(kofxi::cheats_active());

    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "damage1x16", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().damage1_multiplier == 16u);

    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "damage1x1,damage1x33", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().damage1_multiplier == 0u);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("damage boost amplifies only health loss and clamps at zero") {
    CHECK(kofxi::damage_boost_health(112u, 108u, 8u) == 80u);
    CHECK(kofxi::damage_boost_health(10u, 9u, 8u) == 2u);
    CHECK(kofxi::damage_boost_health(4u, 3u, 8u) == 0u);
    CHECK(kofxi::damage_boost_health(3u, 4u, 8u) == 4u);
    CHECK(kofxi::damage_boost_health(112u, 108u, 1u) == 108u);
    CHECK(kofxi::damage_boost_health(0xFFFFu, 108u, 8u) == 108u);
}

TEST_CASE("judge1 and timeN set the arcade timeout helpers, and 'all' leaves them off") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "judge1,time10", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().judge == 1u);
    CHECK(kofxi::cheats().round_time == 10u);
    CHECK(kofxi::cheats_active());
    unsetenv("KOFXI_CHEATS");

    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "time0,time99,timeX,time", 1);  // todos inválidos
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().round_time == 0u);
    CHECK_FALSE(kofxi::cheats_active());
    unsetenv("KOFXI_CHEATS");

    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "all", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().judge == 0u);
    CHECK(kofxi::cheats().round_time == 0u);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("same and timestop tokens are their own options, off by default and not in 'all'") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "all", 1);
    kofxi::parse_cheats_env();
    CHECK_FALSE(kofxi::cheats().same_chars);
    CHECK_FALSE(kofxi::cheats().time_stop);
    unsetenv("KOFXI_CHEATS");

    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "same,timestop", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().same_chars);
    CHECK(kofxi::cheats().time_stop);
    CHECK(kofxi::cheats_active());
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("ldm is its own token, off by default and not in 'all'") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "all", 1);
    kofxi::parse_cheats_env();
    CHECK_FALSE(kofxi::cheats().ldm_any);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "ldm", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().ldm_any);
    CHECK(kofxi::cheats_active());
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("dbgN=value sets raw debug-flag bits and counts as active") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "dbg0=0x100,dbg2=0x8000,dbg1=0x1", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().dbg[0] == 0x100u);
    CHECK(kofxi::cheats().dbg[1] == 0x1u);
    CHECK(kofxi::cheats().dbg[2] == 0x8000u);
    CHECK(kofxi::cheats_active());
    unsetenv("KOFXI_CHEATS");

    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "all", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().dbg[0] == 0u);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("cpustop is its own token, off by default and not in 'all'") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "all", 1);
    kofxi::parse_cheats_env();
    CHECK_FALSE(kofxi::cheats().cpu_stop);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "cpustop", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().cpu_stop);
    CHECK(kofxi::cheats_active());
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("stageN forces one of the nine stages and is off by default") {
    kofxi::set_cheats({});
    CHECK(kofxi::cheats().stage == 0u);
    setenv("KOFXI_CHEATS", "stage5", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().stage == 6u);   // 0 = automatica, 1..9 = etapa 0..8
    CHECK(kofxi::cheats_active());
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "stage9,stage,all", 1);  // fuera de rango o incompleto: se ignoran
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().stage == 0u);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("draw selects the draw judgement mode") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "draw", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().judge == 2u);
    CHECK(kofxi::cheats_active());
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
    CHECK_FALSE(kofxi::cheats_active());
}

TEST_CASE("comments with # are ignored in a cheats spec") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "# ayuda: timestop\nldm  # pone ldm\n#draw\nstage2", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().ldm_any);
    CHECK_FALSE(kofxi::cheats().time_stop);
    CHECK(kofxi::cheats().judge == 0u);
    CHECK(kofxi::cheats().stage == 3u);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("vsmode and vslimitN force the versus win-limit code") {
    kofxi::set_cheats({});
    CHECK(kofxi::cheats().vs_limit == 0u);
    setenv("KOFXI_CHEATS", "vsmode", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().vs_limit == 5u);   // 5 = código 4 (EVENT)
    CHECK(kofxi::cheats_active());
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "vslimit2,vslimit9,vslimit", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().vs_limit == 3u);   // vslimit2 -> código 2 (20 victorias)
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("p2win selects the P2 judgement mode") {
    kofxi::set_cheats({});
    setenv("KOFXI_CHEATS", "p2win", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats().judge == 3u);
    unsetenv("KOFXI_CHEATS");
    kofxi::set_cheats({});
}

TEST_CASE("the retired rematch token cannot enable a cheat") {
    setenv("KOFXI_CHEATS", "rematch", 1);
    kofxi::parse_cheats_env();
    CHECK(kofxi::cheats() == kofxi::CheatOptions{});
    unsetenv("KOFXI_CHEATS");
}
