// Dano del combo en pantalla (fase 10.3).
//
// Solo lee la memoria del juego: no cambia nada de la partida, asi que no puede desincronizar el
// juego en red y cada jugador lo activa o no para si (F2 > NETPLAY > OVERLAY > COMBO DAMAGE).
//
// Datos del juego (documentados por ATG en KOFXI Mad Gear Edition, docs/arcade-combo-damage.md, sobre
// la investigacion de Tortita; codigo propio):
//   equipo de cada lado     0x8C27CB54 + lado * 0x1F8
//   contador de golpes      equipo + 0x57 del que ataca: 1..N durante el combo, 0 al terminar
//   vida de cada personaje  equipo + 0x150 + n * 0x20 + 4 (16 bits, 0x70 = barra llena; un personaje
//                           derrotado queda en 0xFFFF, que cuenta como 0)
// Dano = vida total del rival en el ultimo cuadro sin combo menos su vida total ahora (la vida real
// que perdio, sin calcular la formula de dano del juego). Se muestra desde el 2.o golpe y queda 10
// cuadros despues de que el combo termina; un golpe suelto justo despues no vuelve a mostrar nada.
// Las unidades son las del juego (112 = un personaje entero), las mismas que muestra Mad Gear.
// 0.9.15 (como el port PS2, de las notas de ATG en Mad Gear): el stun que hizo el combo. El medidor de stun de cada
// personaje esta en equipo + 0x150 + n * 0x20 + 8 (16 bits, 112 lleno, baja con los golpes; el mismo lugar que en
// PS2); se mira el del rival que esta en pantalla (equipo + 0x53). El medidor se recupera solo (+1 cada unos 17
// cuadros, tambien durante el combo), asi que se guarda el mayor (inicio - ahora). El golpe que aturde lo vuelve a
// llenar a 112 en el mismo cuadro (un salto de mas de unos puntos): desde ahi el combo hizo inicio - ahora + 112.
// Nunca mas de 112.
#include "kofxi_combo.h"

#include <algorithm>

namespace {

constexpr std::uint32_t kTeam = 0x27CB54u;  // desde 0x8C000000
constexpr std::uint32_t kStride = 0x1F8u;
constexpr unsigned kHold = 10;

struct Side {
    unsigned start = 0;  // vida total del rival antes del combo
    int damage = 0;
    unsigned start_stun = 112, last_stun = 112;  // medidor de stun del rival al empezar el combo y en el cuadro anterior
    int stun = 0;                                // stun que hizo el combo
    bool emptied = false;                        // el combo ya lo aturdio una vez
    unsigned hold = 0;
    bool show = false;
};
Side g_side[2];
std::uint64_t g_frame = ~0ull;

unsigned read8(const unsigned char* ram, std::uint32_t at) { return ram[at]; }
unsigned read16(const unsigned char* ram, std::uint32_t at) { return ram[at] | (ram[at + 1] << 8); }

unsigned team_life(const unsigned char* ram, unsigned side) {
    unsigned sum = 0;
    for (unsigned n = 0; n < 3; ++n) {
        const unsigned hp = read16(ram, kTeam + side * kStride + 0x150u + n * 0x20u + 4u);
        if (hp <= 127u) sum += hp;
    }
    return sum;
}

unsigned point_stun(const unsigned char* ram, unsigned side) {
    const unsigned point = read8(ram, kTeam + side * kStride + 0x53u);
    const unsigned v = point < 3 ? read16(ram, kTeam + side * kStride + 0x150u + point * 0x20u + 8u) : 0u;
    return v <= 112u ? v : 112u;
}

}  // namespace

void kofxi_combo_update(const unsigned char* ram, std::uint64_t frame) {
    if (!ram || frame == g_frame) return;  // un paso por cuadro del juego, aunque se presente dos veces
    g_frame = frame;
    for (unsigned side = 0; side < 2; ++side) {
        Side& s = g_side[side];
        const unsigned hits = read8(ram, kTeam + side * kStride + 0x57u);
        const unsigned life = team_life(ram, 1u - side);
        const unsigned stun = point_stun(ram, 1u - side);
        if (hits == 0) {
            s.start = life;
            s.start_stun = stun;
            s.last_stun = stun;
            s.stun = 0;
            s.emptied = false;
            s.show = s.hold > 0;
            if (s.hold > 0) --s.hold;
            continue;
        }
        s.damage = s.start > life ? static_cast<int>(s.start - life) : 0;
        if (stun > s.last_stun + 4u) s.emptied = true;
        const int dealt = static_cast<int>(s.start_stun) - static_cast<int>(stun) + (s.emptied ? 112 : 0);
        s.stun = std::clamp(std::max(s.stun, dealt), 0, 112);
        s.last_stun = stun;
        if (hits < 2) {
            s.hold = 0;
            s.show = false;
        } else {
            s.hold = kHold;
            s.show = true;
        }
    }
}

int kofxi_combo_stun(unsigned side) {
    if (side > 1 || !g_side[side].show) return -1;
    return g_side[side].stun;
}

int kofxi_combo_damage(unsigned side) {
    if (side > 1 || !g_side[side].show) return -1;
    return g_side[side].damage;
}
