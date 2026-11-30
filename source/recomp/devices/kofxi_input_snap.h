#pragma once
// Entradas del host que el juego lee durante un cuadro y que NO viven en la memoria emulada: el
// estado del mando de P1 (lo escribe el guion de botones o el teclado en el vblank) y la entrada en
// vivo de P2. El rollback las guarda junto a cada estado y las repone al cargar, para que la
// re-simulacion arranque con las mismas entradas que tuvo la primera vez ese cuadro.
#include <cstdint>

#include "dream/runtime/maple/maple.h"

struct KofxiInputSnap {
    dream::maple::ControllerState p1{};
    std::uint16_t p2 = 0xFFFFu;
    bool p2_sampled = false;
};

KofxiInputSnap kofxi_input_capture();
void kofxi_input_apply(const KofxiInputSnap& s);
