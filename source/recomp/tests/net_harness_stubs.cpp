// Banco de prueba de la red (0.9.17): lo que kofxi_net.cpp usa del juego y que el banco no tiene
// (repeticiones, espectadores, historial de botones). Se enlaza con kofxi_net.cpp, la sala y el cifrado, sin el juego.
#include <cstdint>
#include <string>
#include <vector>

#include "kofxi_replay.h"
#include "kofxi_spectate.h"

void kofxi_live_input_net(std::uint16_t, std::uint16_t, bool, bool, bool) {}
void kofxi_replay_net_begin(dream::System&, int, std::uint32_t, unsigned, const std::string&, const std::string&) {}
void kofxi_replay_net_set_tag(std::uint32_t, unsigned, unsigned, unsigned, unsigned) {}
void kofxi_replay_net_end(int) {}
bool kofxi_replay_net_pending(int&, int&) { return false; }
bool kofxi_replay_fighters_present(const unsigned char*) { return false; }
void kofxi_replay_net_key(dream::System&, int, std::uint32_t) {}
void kofxi_replay_net_finish(const std::vector<std::uint32_t>&, const std::vector<std::uint32_t>&, std::uint32_t) {}
void kofxi_replay_net_session_end(int) {}
void kofxi_spect_host_init(GekkoNetAdapter*, const std::string&, const std::string&, const std::string&,
                           KofxiSpectHostSource) {}
bool kofxi_spect_host_packet(const void*, unsigned, const unsigned char*, unsigned) { return false; }
void kofxi_spect_host_frame(dream::System&, int, bool) {}
void kofxi_spect_host_newset(unsigned) {}
unsigned kofxi_spect_host_count() { return 0; }
std::string kofxi_spect_host_last_join(double& s) {
    s = 0;
    return {};
}
void kofxi_spect_host_shutdown() {}
void kofxi_spect_host_report() {}
