#include <doctest.h>
#include "direct_selection.h"
#include <map>

namespace {
struct Writes {
    std::map<std::uint32_t, std::uint8_t> bytes;
    void write8(std::uint32_t address, std::uint8_t value) { bytes[address] = value; }
};
}

TEST_CASE("direct selection prepares committed and visible character fields only") {
    Writes memory;
    const kofxi::DirectTeams teams{{{{0, 1, 2}}, {{7, 6, 9}}}};
    REQUIRE(kofxi::prepare_direct_team_records(memory, teams));
    CHECK(memory.bytes.size() == 48);
    for (unsigned side = 0; side < 2; ++side) {
        for (unsigned slot = 0; slot < 3; ++slot) {
            const auto record = 0x8C27CCA0u + side * 0x1F8u + slot * 0x20u;
            CHECK(memory.bytes.at(record) == 0);
            CHECK(memory.bytes.at(record + 1) == teams[side][slot]);
            CHECK(memory.bytes.at(record + 2) == 0);
            CHECK(memory.bytes.at(record + 3) == 0);
            CHECK(memory.bytes.at(record + 4) == teams[side][slot]);
            CHECK(memory.bytes.at(record + 5) == 0);
            CHECK(memory.bytes.at(record + 6) == 0);
            CHECK(memory.bytes.at(record + 7) == 0xFF);
            CHECK(memory.bytes.count(record + 8) == 0);  // health
            CHECK(memory.bytes.count(record + 16) == 0);  // leader/order flags
        }
    }
}

TEST_CASE("invalid direct teams fail before any guest write") {
    Writes memory;
    kofxi::DirectTeams teams{{{{0, 1, 2}}, {{7, 6, 40}}}};
    CHECK_FALSE(kofxi::prepare_direct_team_records(memory, teams));
    CHECK(memory.bytes.empty());
    teams[1][2] = 7;
    CHECK_FALSE(kofxi::prepare_direct_team_records(memory, teams));
    CHECK(memory.bytes.empty());
}

TEST_CASE("scene cleanup handoff requires guest completion and retired backing") {
    CHECK(kofxi::direct_scene_cleanup_complete(0, 0, 5));
    for (unsigned state = 0; state < 5; ++state)
        CHECK_FALSE(kofxi::direct_scene_cleanup_complete(0, 0, state));
    CHECK_FALSE(kofxi::direct_scene_cleanup_complete(0x8CABC360u, 0, 5));
    CHECK_FALSE(kofxi::direct_scene_cleanup_complete(0, 0x8C3698A4u, 5));
}
