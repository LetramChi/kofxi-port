// 0.9.24: medicion del retraso de los controles dentro del juego. Ver kofxi_input_audit.h.
#include "kofxi_input_audit.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "kofxi_framedata.h"

namespace {

// Registro de la placa del jugador 1 (sx_Input): on, off, press, release (Uint32), desde 0x8C38C240.
constexpr std::uint32_t kSxInputPlayer0 = 0x38C240u;
// Botones de golpe en Maple (A, B, C, D, X, Y, Z): todo menos direcciones, Start, moneda, servicio y test.
constexpr std::uint16_t kAttackMask = (1u << 0) | (1u << 1) | (1u << 2) | (1u << 8) | (1u << 9) | (1u << 10) | (1u << 11);
constexpr unsigned kTimeout = 30;  // cuadros: si no reacciona en medio segundo, no cuenta

struct Event {
    std::uint64_t pressed = 0;      // cuadro en que el boton quedo fijado para el juego
    std::uint16_t buttons = 0;
    unsigned start_action = 0;
    int board = -1, action = -1;    // cuadros hasta el registro de la placa y hasta el golpe
};

struct State {
    bool checked = false, on = false;
    std::uint16_t last_held = 0;
    bool pending = false;
    Event cur;
    std::vector<Event> done;
    unsigned dropped = 0;
    bool registered = false;
} A;

std::uint32_t rd32(const unsigned char* ram, std::uint32_t off) {
    std::uint32_t v;
    std::memcpy(&v, ram + off, 4);
    return v;
}

std::string summary_of(const std::vector<int>& v) {
    if (v.empty()) return "-";
    std::vector<int> s = v;
    std::sort(s.begin(), s.end());
    char b[96];
    std::snprintf(b, sizeof b, "median %d, min %d, max %d", s[s.size() / 2], s.front(), s.back());
    return b;
}

}  // namespace

bool kofxi_input_audit_enabled() {
    if (!A.checked) {
        A.checked = true;
        const char* e = std::getenv("KOFXI_INPUT_AUDIT");
        A.on = e && *e && std::strcmp(e, "0") != 0;
        if (A.on) std::fprintf(stderr, "input audit: on (logs/input_audit.txt al salir)\n");
    }
    return A.on;
}

void kofxi_input_audit_frame(const unsigned char* ram, std::uint64_t frame, std::uint16_t held_p1) {
    if (!kofxi_input_audit_enabled() || !ram) return;
    if (!A.registered) {
        A.registered = true;
        std::atexit(kofxi_input_audit_close);
    }
    const std::uint16_t rising = static_cast<std::uint16_t>(held_p1 & ~A.last_held & kAttackMask);
    A.last_held = held_p1;
    const FdActor actor = kofxi_fd_read_actor(ram, 0);
    if (A.pending) {
        Event& e = A.cur;
        const int age = static_cast<int>(frame - e.pressed);
        if (e.board < 0 && rd32(ram, kSxInputPlayer0 + 8) != 0) e.board = age;  // press de la placa
        if (e.action < 0 && actor.valid && actor.action != e.start_action && kofxi_fd_is_attack_action(actor.action))
            e.action = age;
        if (e.board >= 0 && e.action >= 0) {
            A.done.push_back(e);
            A.pending = false;
        } else if (age > static_cast<int>(kTimeout)) {
            if (e.board >= 0) A.done.push_back(e);  // la placa lo vio pero no hubo golpe (salto cancelado, etc.)
            else ++A.dropped;
            A.pending = false;
        }
    }
    // Un golpe nuevo solo con el personaje libre (sin golpe en curso que lo retenga) y sin otro pendiente.
    if (!A.pending && rising && actor.valid && kofxi_fd_classify(actor, false) == FdPhase::Free) {
        A.cur = Event{};
        A.cur.pressed = frame;
        A.cur.buttons = rising;
        A.cur.start_action = actor.action;
        A.pending = true;
    }
}

void kofxi_input_audit_close() {
    if (!A.on || (A.done.empty() && !A.dropped)) return;
    std::error_code ec;
    std::filesystem::create_directories("logs", ec);
    std::FILE* f = std::fopen("logs/input_audit.txt", "wb");
    if (!f) return;
    std::vector<int> board, action;
    std::fprintf(f, "KOF XI input audit (KOFXI_INPUT_AUDIT=1)\n");
    std::fprintf(f, "frame pressed, buttons (Maple), frames to the board record (sxInputPlayer[0].press), "
                    "frames to the attack (-1: no attack)\n");
    for (const Event& e : A.done) {
        std::fprintf(f, "%llu %04x %d %d\n", static_cast<unsigned long long>(e.pressed), e.buttons, e.board, e.action);
        if (e.board >= 0) board.push_back(e.board);
        if (e.action >= 0) action.push_back(e.action);
    }
    const std::string sb = summary_of(board), sa = summary_of(action);
    std::fprintf(f, "\npresses: %zu measured, %u not seen by the board in %u frames\n", A.done.size(), A.dropped, kTimeout);
    std::fprintf(f, "board record: %s\nattack starts: %s\n", sb.c_str(), sa.c_str());
    std::fclose(f);
    std::fprintf(stderr, "input audit: %zu golpes; placa %s; golpe %s (logs/input_audit.txt)\n", A.done.size(),
                 sb.c_str(), sa.c_str());
    A.done.clear();
    A.dropped = 0;
}
