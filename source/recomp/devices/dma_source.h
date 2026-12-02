// Origen de datos del GD-DMA (System Bus G1, SB_GDST). Desacopla el DMA del modelo de disco del
// runtime (runtime/gdrom solo lee de un Disc): en Atomiswave el "periferico" G1 es el cartucho,
// que sirve bloques de 32 bytes segun los registros AW_*.
#pragma once

#include <cstdint>

namespace kofxi {

class DmaSource {
public:
    virtual ~DmaSource() = default;
    // El juego acaba de disparar SB_GDST: destino fisico y longitud programados (solo trazas).
    virtual void dma_begin(std::uint32_t /*dest*/, std::uint32_t /*len*/) {}
    // Copia hasta `want` bytes (multiplo de 2) en dst y avanza el puntero interno. Devuelve los
    // bytes servidos (<= min(want, 32)); 0 = se leyo mas alla del final de la ROM.
    virtual std::uint32_t dma_read(std::uint8_t* dst, std::uint32_t want) = 0;
};

}  // namespace kofxi
