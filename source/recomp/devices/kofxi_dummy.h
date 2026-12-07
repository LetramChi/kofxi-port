// Muneco de practica (TRAINING > DUMMY, despues de la 9.11).
//
// El muneco se maneja simulando su control: en cada vblank real sin red (y sin repeticion en curso) se mira
// la RAM y se decide que direccion mantener (atras para cubrirse, abajo para agacharse, arriba para saltar).
// No escribe la RAM del juego: el juego reacciona igual que con una persona, la grabacion de repeticiones
// guarda esas entradas y el historial las muestra. Solo sirve en un lado que maneja un jugador: la CPU no
// lee el control (se avisa en pantalla).
#pragma once
#include <cstdint>

#include <array>
#include <string>

#include "kofxi_dummy_rec.h"
#include "kofxi_framedata.h"

enum class DummyGuard : unsigned char { Off = 0, Always = 1, AfterFirst = 2, Random = 3 };

struct DummyConfig {
    unsigned sides = 0;        // bit 0 = P1, bit 1 = P2
    DummyGuard guard = DummyGuard::Off;
    bool crouch_guard = false; // GUARD TYPE: false de pie, true agachado
    unsigned stance = 0;       // 0 de pie, 1 agachado, 2 salto vertical, 3 salto adelante, 4 salto atras
    bool swap = false;         // CONTROL SWAP: el mando de P1 maneja a P2 (y el de P2, si hay, a P1)
    bool allowed = false;      // sin red y sin repeticion (lo decide quien llama)
};

// Direcciones del control (activas en alto), mismos bits que el mando DC.
constexpr std::uint16_t kDummyUp = 1u << 4, kDummyDown = 1u << 5, kDummyLeft = 1u << 6, kDummyRight = 1u << 7;
constexpr std::uint16_t kDummyDirs = kDummyUp | kDummyDown | kDummyLeft | kDummyRight;

// Lo que se ve en pantalla: aviso de hueco en un combo y aviso de lado de CPU.
struct DummyView {
    bool gap[2] = {false, false};
    unsigned gap_frames[2] = {0, 0};
    bool cpu_side[2] = {false, false};  // DUMMY en un lado que maneja la CPU: no hace nada
    // Grabacion (TRAINING > RECORDING): estado, cuadros grabados, casilla que suena y lado.
    RecState rec = RecState::Idle;
    unsigned rec_frames = 0, rec_slot = 0, rec_side = 1;
    bool rec_reversal = false;      // la grabacion en curso es REVERSAL
    unsigned countdown = 0;         // cuadros que faltan para GO
    unsigned since_go = 0;          // cuadros grabados desde GO
    RevResult rev = RevResult::None;  // ultimo reversal: OK / MISSED
    int rev_late = 0;               // 1 = primer cuadro libre
    unsigned rev_action = 0;        // accion con la que salio
};

// Logica pura (se prueba sin el juego). Un paso por cuadro de pelea con los dos personajes.
class DummyLogic {
public:
    void configure(const DummyConfig& c);
    // Devuelve las direcciones a mantener de cada lado (0 = no tocar el control de ese lado).
    void step(const FdActor a[2], bool fight, std::uint16_t dirs[2]);
    const DummyView& view() const { return v_; }
    void reset();

    static constexpr unsigned kQuiet = 30;        // cuadros libres y sin ataque para volver a dejar entrar el 1er golpe
    static constexpr unsigned kShotTail = 90;     // ataque sin caja (proyectil): seguir cubriendose un rato
    static constexpr unsigned kShotMin = 8;       // un ataque sin caja mas corto no es un proyectil (golpe cortado)
    static constexpr unsigned kNear = 300;        // distancia a la que un golpe en arranque ya obliga a cubrirse
    static constexpr unsigned kComboWindow = 120; // cuadros libres tras un golpe que todavia cuentan como combo
    static constexpr unsigned kGapShow = 150;     // cuadros que se ve el aviso de hueco

private:
    struct Side {
        bool armed = false;       // DESPUES DEL 1er GOLPE: ya recibio el primero
        unsigned quiet = 0;
        unsigned tail = 0;        // cuadros que sigue cubriendose tras un ataque sin caja
        unsigned opp_action = 0;  // ataque actual del rival
        bool opp_box = false;     // ese ataque ya tuvo caja
        unsigned opp_len = 0;     // cuadros que lleva ese ataque
        bool roll = true;         // AL AZAR: se cubre de este ataque
        bool combo = false;       // recibio un golpe y no se ha soltado
        unsigned free = 0;        // cuadros fuera del aturdimiento desde el ultimo golpe
        unsigned prev_hitstop = 0;
        unsigned gap_ttl = 0;
    } s_[2];
    DummyConfig c_;
    DummyView v_;
    std::uint32_t rng_ = 0x2545F491u;
    bool random_guard();
};

// Para el juego (hilo de la emulacion): configuracion desde F2, un paso por vblank real y aplicar al control.
void kofxi_dummy_configure(const DummyConfig& c);
// p1_in / p2_in: botones DC (activos en bajo) que llegan a cada lado este cuadro, antes del muneco.
void kofxi_dummy_frame(const unsigned char* ram, std::uint16_t p1_in = 0xFFFFu, std::uint16_t p2_in = 0xFFFFu);
// buttons: botones DC activos en bajo de ese lado. Si ese lado es muneco y el jugador no toca ninguna direccion,
// se reemplazan las direcciones por las del muneco.
std::uint16_t kofxi_dummy_apply(unsigned side, std::uint16_t buttons);
DummyView kofxi_dummy_view();  // copia para dibujar (cualquier hilo)
// CONTROL SWAP encendido y permitido (sin red y sin repeticion).
bool kofxi_dummy_swap();
// JOIN P2: une al jugador 2 (moneda y START en su control, unos cuadros). Solo sin red; avanza con kofxi_dummy_frame.
void kofxi_dummy_join_p2();
// Botones (activos en alto) que agrega JOIN P2 en el cuadro actual, para el control de P2.
std::uint16_t kofxi_dummy_join_bits(unsigned step);

// Grabacion: configuracion, carpeta de las casillas (se cargan al fijarla), atajo del boton de seleccion y
// ordenes desde F2.
void kofxi_dummy_rec_configure(const RecConfig& c);
void kofxi_dummy_rec_dir(const std::string& dir);
// Boton de TRAINING > GRABAR/REPRODUCIR (Controllers; R3 / F5 de fabrica) en este vblank. No es un boton del
// juego: nunca llega a la placa. ram nulo = sin atajo (red, repeticion).
void kofxi_dummy_hotkey(const unsigned char* ram, bool pressed);
// Se cargo un estado (punto de batalla o TAKE OVER).
void kofxi_dummy_after_load();
enum class RecCmd { Record, Play, Stop, Clear };
void kofxi_dummy_rec_cmd(RecCmd cmd);
std::array<unsigned, DummyRec::kSlots> kofxi_dummy_rec_lengths();
// Tipo de cada casilla (true = REVERSAL), para el menu.
std::array<bool, DummyRec::kSlots> kofxi_dummy_rec_types();
