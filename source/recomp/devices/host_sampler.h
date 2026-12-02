#pragma once
#include <cstdint>
// Optional Windows x64 host diagnostics; never serialised as guest state.
void kofxi_host_sample_start();
void kofxi_host_sample_frame(std::uint64_t frame);
void kofxi_host_frame_time(std::uint64_t frame, std::uint64_t cycles);
void kofxi_host_sample_stop();
