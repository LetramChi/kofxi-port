#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "dream/runtime/maple/maple.h"
namespace dream { class System; }

// Opt-in title adapter. The Python launcher prepares a validated native spec.
void kofxi_versus_init();
void kofxi_install_launch_trace(dream::System& sys);
void kofxi_install_text_probe(dream::System& sys);
bool kofxi_versus_active();
bool kofxi_versus_arcade_capture();
bool kofxi_versus_ready();
std::uint64_t kofxi_versus_origin();
void kofxi_versus_record_manual_contact(const unsigned char* ram,
                                       std::uint32_t box1, std::uint32_t box2);
bool kofxi_versus_interactive();
bool kofxi_versus_tick(dream::System&, dream::maple::ControllerState&);
std::uint16_t kofxi_versus_p2();
void kofxi_set_p2_live_input(std::uint16_t buttons);
bool kofxi_has_p2_live_input();
std::uint16_t kofxi_p2_live_input();
void kofxi_versus_manual(std::uint16_t p1, std::uint16_t p2);
void kofxi_versus_arcade_controls(const dream::maple::ControllerState& p1, std::uint16_t p2);
void kofxi_versus_capture(dream::System&, const std::vector<std::uint32_t>&,
                          const std::uint32_t* regs);
std::string kofxi_versus_error();
