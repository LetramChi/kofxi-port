// 0.9.25 (S2 del plan de servicios nativos, medicion): registro de las lecturas del cartucho.
//
// El juego lee sus archivos con gdFs -> sxFs (shinobi_aw): las pide, sxFs las encola y las corre por DMA de G1 desde
// el vblank. El port emula ese DMA con el ritmo de Flycast (27 ciclos del SH-4 por byte), asi que el cuadro en que
// termina cada lectura es parte de la simulacion. Antes de leer los archivos en nativo hay que saber cuantas
// lecturas hay, cuanto tardan y si alguna cae en plena pelea.
//
// Con KOFXI_LOAD_LOG=1 se mira cada cuadro la tabla de archivos de sxFs (sxFsFile, puntero en 0x8C148148;
// sxFsMaxOpen en 0x8C148138; 64 bytes por archivo) y se anota en logs/load_log.txt cada lectura: cuadro en que
// empieza, cuadros que tarda, posicion en el cartucho (fad), tamano y si habia pelea. Solo lee la RAM: fuera de
// KOFXI_SIM_ID.
#pragma once

#include <cstdint>

bool kofxi_load_log_enabled();
void kofxi_load_log_frame(const unsigned char* ram, std::uint64_t frame, bool in_fight);
void kofxi_load_log_close();
