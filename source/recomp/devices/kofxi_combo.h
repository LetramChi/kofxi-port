// Dano del combo en pantalla (fase 10.3). Ver kofxi_combo.cpp.
#pragma once
#include <cstdint>

// Una vez por cuadro presentado, con la RAM del juego (0x8C000000) tal como se ve en pantalla.
void kofxi_combo_update(const unsigned char* ram, std::uint64_t frame);
// Dano del combo del lado `side` (0 = P1, 1 = P2, el lado que ataca) si hay que mostrarlo; -1 si no.
int kofxi_combo_damage(unsigned side);
// 0.9.15: el stun que hizo ese combo (0..112), mientras se muestra el dano; -1 si no.
int kofxi_combo_stun(unsigned side);
