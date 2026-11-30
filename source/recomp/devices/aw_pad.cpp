#include "aw_pad.h"

#include <cstdio>
#include <cstdlib>

std::uint16_t g_kofxi_lag_watch = 0;
bool g_kofxi_lag_seen = false;

namespace kofxi {

std::uint16_t dc_to_aw_buttons(std::uint16_t dc) noexcept {
    struct Map {
        unsigned dc_bit;
        std::uint16_t aw_mask;
    };
    static constexpr Map kMap[] = {
        {0, 1u << 0},    // blowback (E): DC C -> BTN2
        {1, 1u << 1},    // hp (C): DC B -> BTN1
        {2, 1u << 2},    // lp (A): DC A -> BTN0
        {3, 1u << 3},    // Start
        {4, 1u << 4},    // Up
        {5, 1u << 5},    // Down
        {6, 1u << 6},    // Left
        {7, 1u << 7},    // Right
        {8, 1u << 9},    // hk (D): DC Z -> BTN4
        {9, 1u << 9},    // hk (D): DC Y -> BTN4
        {10, 1u << 10},  // lk (B): DC X -> BTN3
        // bit 11 (D) = moneda: no va por maple
        {12, 1u << 13},  // Up2   -> SERVICE
        {13, 1u << 14},  // Down2 -> TEST
    };
    std::uint16_t aw = 0xFFFF;
    for (const auto& m : kMap)
        if ((dc & (1u << m.dc_bit)) == 0)
            aw = static_cast<std::uint16_t>(aw & ~m.aw_mask);
    // exclusion mutua (mutualExclusion de Flycast): ambos pulsados -> ninguno
    if ((aw & 0x30u) == 0) aw |= 0x30u;
    if ((aw & 0xC0u) == 0) aw |= 0xC0u;
    return aw;
}

dream::maple::Reply AwPad::handle(std::uint8_t command, const std::uint32_t* args,
                                  std::size_t nwords, dream::maple::Payload& out) {
    using namespace dream::maple;
    switch (command) {
        case kDeviceRequest:
        case kAllStatusReq: {
            ++device_requests;
            out.u32(kInput);
            out.u32(0xFF663F00u);  // capacidades del mando AW (Flycast)
            out.u32(0);
            out.u32(0);
            out.u8(0xFF);
            out.u8(0);
            out.str("Dreamcast Controller", 30);
            out.str("Produced By or Under License From SEGA ENTERPRISES,LTD.", 60);
            out.u16(0x01AE);
            out.u16(0x01F4);
            if (command == kAllStatusReq) {
                const char* extra =
                    "Version 1.010,1998/09/28,315-6211-AB   ,Analog Module : The 4th Edition.5/8  "
                    "+DF";
                for (const char* p = extra; *p; ++p) out.u8(static_cast<std::uint8_t>(*p));
                while (out.bytes().size() % 4) out.u8(0);
                return kDeviceStatusAll;
            }
            return kDeviceStatus;
        }
        case kGetCondition: {
            if (nwords < 1 || args[0] != kInput)
                return kUnknownFunction;
            ++condition_reads;
            const std::uint16_t raw = buttons_ ? buttons_() : 0xFFFF;
            // Prueba de lag (fase 9.6): ¿el juego ya leyo la pulsacion que se esta midiendo? Solo P1
            // (el puerto A es el unico que guarda el Controller de dream-recomp).
            if (owned_ && g_kofxi_lag_watch && (raw & g_kofxi_lag_watch) == 0) g_kofxi_lag_seen = true;
            const std::uint16_t aw = dc_to_aw_buttons(raw);
            if (aw != 0xFFFF) {
                ++nonzero_buttons;
                // Traza opt-in para distinguir "el juego no sondea" de "el mando AW responde".
                if (const char* trace = std::getenv("KOFXI_INPUT_TRACE"); trace && *trace && *trace != '0')
                    std::fprintf(stderr, "kofxi AW pad: condition buttons=%04x reads=%llu\n",
                                 aw, (unsigned long long)condition_reads);
            }
            out.u32(kInput);
            out.u16(aw);
            for (int axis = 0; axis < 6; ++axis)
                out.u8(0x80);  // sin ejes analogicos: reposo
            return kDataTransfer;
        }
        case kDeviceReset:
        case kDeviceKill:
            return kDeviceReply;
        default:
            return kUnknownCommand;
    }
}

}  // namespace kofxi
