#pragma once
#include <array>
#include <cstdint>

namespace kofxi {
using DirectTeams = std::array<std::array<std::uint8_t, 3>, 2>;

// 0D9370 publishes state 5 after retiring the old scene's arena and owners.
// Check at the handoff; the state byte is reused by later scene activity.
inline bool direct_scene_cleanup_complete(std::uint32_t backing, std::uint32_t arena,
                                          std::uint8_t state) {
    return backing == 0 && arena == 0 && state == 5;
}

// Host configuration for the diagnostic direct-entry path, not a recovered gameplay override.
// 06C984 copies the selected ID/color/variant at +4/+5/+6 into +1/+2/+3 of each
// 32-byte record at team+0x14C. 0CA158 reads +1 when it initializes actor+0xEA.
// The old experiment seeded only +4, leaving the committed ID and colors stale.
// This byte layout alone is NOT a complete selection-finalization boundary: without prior
// scene cleanup it fails a RAM-backed file allocation. Keep it opt-in; tests prove only writes.
template <class Memory>
bool prepare_direct_team_records(Memory& memory, const DirectTeams& teams) {
    // Reject the complete request before changing anything. Only the AW roster is supported;
    // this does not bypass the game's unlocks in the interactive launcher.
    for (const auto& team : teams) {
        for (unsigned slot = 0; slot < 3; ++slot) {
            if (team[slot] >= 40) return false;
            for (unsigned earlier = 0; earlier < slot; ++earlier)
                if (team[earlier] == team[slot]) return false;
        }
    }
    for (unsigned side = 0; side < 2; ++side) {
        for (unsigned slot = 0; slot < 3; ++slot) {
            const auto record = 0x8C27CCA0u + side * 0x1F8u + slot * 0x20u;
            memory.write8(record, 0);  // committed selection marker (0686B6)
            memory.write8(record + 1, teams[side][slot]);
            memory.write8(record + 2, 0);  // color 0, as in the natural reference
            memory.write8(record + 3, 0);  // variant 0
            memory.write8(record + 4, teams[side][slot]);
            memory.write8(record + 5, 0);
            memory.write8(record + 6, 0);
            memory.write8(record + 7, 0xFF);  // unassigned transient selection state
        }
    }
    return true;
}
}  // namespace kofxi
