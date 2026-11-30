#pragma once

#include <cstdint>

namespace kofxi {

// Keep the existing every/from/to semantics independently testable from the
// runtime callback that performs the actual hash.
constexpr bool state_hash_selected_frame(std::uint64_t frame, std::uint64_t every,
                                         std::uint64_t from, std::uint64_t to) noexcept {
    return every != 0 && frame >= from && frame <= to && frame % every == 0;
}

}  // namespace kofxi
