#include <doctest.h>

#include "state_hash_sampling.h"

TEST_CASE("state hash samples obey the configured frame window and cadence") {
    using kofxi::state_hash_selected_frame;

    CHECK(state_hash_selected_frame(0, 1, 0, 100));
    CHECK(state_hash_selected_frame(12, 3, 10, 20));
    CHECK_FALSE(state_hash_selected_frame(11, 3, 10, 20));
    CHECK_FALSE(state_hash_selected_frame(9, 3, 10, 20));
    CHECK_FALSE(state_hash_selected_frame(21, 3, 10, 20));
}

TEST_CASE("a zero state hash cadence never selects a frame") {
    CHECK_FALSE(kofxi::state_hash_selected_frame(0, 0, 0, ~std::uint64_t{0}));
    CHECK_FALSE(kofxi::state_hash_selected_frame(60, 0, 0, ~std::uint64_t{0}));
}
