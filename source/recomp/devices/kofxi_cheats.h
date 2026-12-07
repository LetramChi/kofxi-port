// Cheats de entrenamiento opt-in del host. No son parte del juego original ni una
// aceptación de gameplay: escriben RAM guest cada frame con PC 0 para distinguir la
// intervención del host de un store del SH-4.
//
// Se activan desde la página CHEATS del menú del host (o con KOFXI_CHEATS=... en
// pruebas headless). Todo off por defecto.
#pragma once

#include <cstdint>

namespace dream { class System; class Memory; }

namespace kofxi {

struct CheatOptions {
    bool health[2] = {false, false};  // vida infinita: el punto activo se rellena a 112 cada vblank
    bool super[2] = {false, false};   // team+0x88 a 0xE0 (224)
    bool tag[2] = {false, false};     // team+0x8C a 0xE0 (224)
    bool p2_ko = false;               // P2 con 1 de vida (one hit kill)
    bool p1_ko = false;               // P1 con 1 de vida; p1_ko+p2_ko = BOTH
    unsigned damage1_multiplier = 0;   // amplifica pérdidas de vida del equipo P2 (0=off; token damage1xN)
    // Todos los luchadores (time release + jefes): máscara de liberación 0x8C18F09A a 0xFF, el
    // mismo valor que el port AllFighters de Darksoft fija en 0x8C06665A (mov #0 -> mov #-1).
    bool unlock_bosses = false;
    // Judgement fijo (s16 0x8C27D392, +P1 / -P2, clamp +-90): 1 = P1 gana por tiempo (+90), 2 = empate (0),
    // 3 = P2 gana por tiempo (-90). Con 0 el juego declara empate si las dos cuentas de líder por lado
    // coinciden (0x8C0CC254). Medido en versus: el empate deja a ambos actores fuera 180 frames antes, con
    // las dos vidas a 0 (doble KO), y cae en la cadena de fin/continue. Tokens: judge1, draw, p2win.
    unsigned judge = 0;
    // Tope del reloj de ronda en segundos (0 = sin tope). Solo recorta valores entre N+1 y 99
    // de 0x8C27CB78; el underflow que dispara el timeover no se toca.
    unsigned round_time = 0;
    // Flags del menú de debug retail (g_dbgmenu_flags, docs/research/kofxi_debug_menu.md):
    // same_chars = PS SAME (repetir personaje en el equipo), time_stop = Time Stop (reloj de
    // ronda congelado). unlock_bosses también enciende PS GAI..MAGAKI. El host solo toca sus
    // propios bits y los limpia al apagar la opción.
    bool same_chars = false;
    bool time_stop = false;
    // Tiempo de seleccion infinito (despues de la 9.11): fuera de la pelea la cuenta regresiva de la seleccion de
    // personajes (segundo 0x8C18EF28, subcontador 0x8C18EF2A de 90 cuadros) y la de lider y orden (segundo
    // 0x8C18EF2C, encontrado en el juego) no bajan. Token: selectfree.
    bool select_free = false;
    // L CMD FREE (grupo 1, 0x20000000): salta el chequeo de líder de la rutina de comandos
    // 0x8C07C854, así que el LDM sale con cualquier personaje del equipo.
    bool ldm_any = false;
    // Seq Stop (grupo 0, 0x8000): la CPU no hace nada. Medido por el usuario en training/arcade; sin
    // comprobar en un versus de dos humanos.
    bool cpu_stop = false;
    // Etapa forzada: 0 = automática, 1..9 = etapa 0..8 (00_CAMBODIA .. 08_BOSS2). Escribe el byte
    // 0x8C2179A0 que decide el fondo y los datos de etapa (0x8C0857F4 lo calcula: al azar en un
    // versus de dos humanos, por progresión en arcade). Token: stage0..stage8.
    unsigned stage = 0;
    // Límite de victorias del versus: byte 0x8C369E13 (lo calcula 0x8C0D9F10 desde GAME SETTINGS: VERSUS LIMIT y
    // VS MODE). 0 = el de los ajustes; 1..5 = valor+1 del código del juego: 0 sin límite, 1 = 10, 2 = 20, 3 = 30 y
    // 4 = «EVENT» (VS MODE ON: límite 1 y cambio de lados). Tokens: vslimit0..vslimit3 y vsmode (código 4).
    unsigned vs_limit = 0;
    // Bits crudos de g_dbgmenu_flags por grupo (0x8C35AB38/3C/40), para banderas sin fila propia.
    // Token de entorno: dbg0=0x100, dbg1=..., dbg2=...
    std::uint32_t dbg[3] = {0, 0, 0};
    bool operator==(const CheatOptions&) const = default;
};

// Lee KOFXI_CHEATS ("health1,super1,tag1,ko1,ko2,ko,damage1,damage1xN,unlock,same,stageN,vslimitN,vsmode,timestop,ldm,cpustop,judge1,draw,p2win,timeN,all,none", N=2..32;
// "all" no incluye ko, unlock, same, timestop, ldm, cpustop, judge ni timeN) una vez al registrar
// dispositivos. Es el camino headless; el menú usa set_cheats().
void parse_cheats_env();

void set_cheats(const CheatOptions& options);
const CheatOptions& cheats() noexcept;

// Repeticiones (fase 11): todo lo que los trucos recuerdan entre cuadros (opciones y bits propios), para
// que una pelea grabada con trucos se repita igual. Se guarda al empezar a grabar y se repone al
// reproducir; al terminar se vuelve a poner lo que habia.
struct CheatRuntime {
    CheatOptions options;
    std::uint32_t owned[3] = {0, 0, 0};
    std::uint8_t life_prev[2] = {0, 0};
    std::int32_t damage1_point = -1;
    std::uint16_t damage1_health = 0;
    bool damage1_armed = false;
    std::uint64_t frame = ~0ull;
};
CheatRuntime cheat_runtime() noexcept;
void set_cheat_runtime(const CheatRuntime& r) noexcept;
// Reproduccion de una pelea en red: las reglas de la red (personajes desbloqueados por tiempo, sin
// trucos) aunque no haya sesion.
void set_replay_net_rules(bool on) noexcept;
// Mientras se reproduce, set_cheats() no toca los trucos de la repeticion: el cambio queda en espera
// y se aplica al quitar el bloqueo (al volver al juego).
void set_replay_cheat_lock(bool on);
bool cheats_active() noexcept;
// Amplify a newly observed health loss, preserving the already-applied loss and clamping at zero.
std::uint16_t damage_boost_health(std::uint16_t previous, std::uint16_t current,
                                  unsigned multiplier) noexcept;
// Keep host-written point-health instrumentation out of the observed damage delta.
void damage_boost_note_external_health_write(unsigned side, unsigned point,
                                             std::uint16_t health) noexcept;
// Se llama una vez por vblank desde boot_main; no añade eventos al scheduler.
void apply_cheats(dream::System& sys);

}  // namespace kofxi
