// Mando Atomiswave por maple. Modelo de Flycast core/hw/maple/maple_devs.cpp
// (maple_atomiswave_controller, GPL-2.0) y maple_cfg.cpp (awave_button_mapping):
//   - funcion de entrada 0x01000000, capacidades 0xFF663F00 (6 ejes analogicos; C B A Start
//     arriba/abajo/izq/der, Z Y X, D2/U2...), GetCondition = botones (u16, activos en bajo) + 6 ejes.
//   - los botones AW salen de los del Dreamcast con esta correspondencia (mismo que Flycast):
//         DC C -> BTN2 (bit0)   DC B -> BTN1 (bit1)   DC A -> BTN0 (bit2)   Start (bit3)
//         DC X -> BTN3 (bit10)  DC Y/Z -> BTN4 (bit9) direcciones (bits 4-7)
//         DC Up2 -> SERVICE (bit13)   DC Down2 -> TEST (bit14)
//         DC D -> MONEDA (no va por maple: la lee AwBoard en 0x600280)
//   - arriba+abajo o izquierda+derecha a la vez se anulan.
// La fuente de botones es el estado del Controller de dream-recomp (el que mueve --press).
// Nombres canonicos KOF XI: lp=BTN0 (A), hp=BTN1 (C), blowback=BTN2 (E), lk=BTN3 (B),
// hk=BTN4 (D), coin=DC D; service/test/start/up/down/left/right.
#pragma once

#include <cstdint>
#include <functional>
#include <memory>

#include "dream/runtime/maple/maple.h"

namespace kofxi {

// Botones DC (activos en bajo, orden Katana) -> botones AW (activos en bajo).
std::uint16_t dc_to_aw_buttons(std::uint16_t dc_active_low) noexcept;
// ¿Esta pulsada la moneda (DC D, bit 11)?
inline bool dc_coin_pressed(std::uint16_t dc_active_low) noexcept {
    return (dc_active_low & (1u << 11)) == 0;
}

class AwPad final : public dream::maple::Device {
public:
    using ButtonsFn = std::function<std::uint16_t()>;  // botones DC, activos en bajo
    // `owned` mantiene vivo el Controller de dream-recomp cuyo estado usa boot_main (--press).
    explicit AwPad(ButtonsFn buttons, std::unique_ptr<dream::maple::Controller> owned = nullptr)
        : buttons_(std::move(buttons)), owned_(std::move(owned)) {}

    std::uint32_t functions() const noexcept override { return dream::maple::kInput; }
    dream::maple::Reply handle(std::uint8_t command, const std::uint32_t* args, std::size_t nwords,
                               dream::maple::Payload& out) override;
    std::uint64_t condition_reads = 0, device_requests = 0, nonzero_buttons = 0;

private:
    ButtonsFn buttons_;
    std::unique_ptr<dream::maple::Controller> owned_;
};

}  // namespace kofxi
