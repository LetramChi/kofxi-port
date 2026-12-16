// Registro de cuadros (investigacion del medidor de cuadros, despues de la 9.11).
//
// Solo lee la RAM del juego y escribe archivos: no cambia nada de la partida. Se enciende con
// --registrar-cuadros (o KOFXI_FRAME_LOG=1) y solo corre sin red: en la pelea propia y al ver una
// repeticion. Deja en logs/cuadros/ un CSV cuadro a cuadro de los dos personajes y un resumen con
// arranque, activo, recuperacion, aturdimiento del rival y ventaja de cada golpe.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Fase de un personaje en un cuadro (la letra es la que va al CSV).
enum class FdPhase : char {
    None = '-',      // no hay pelea o no se encontro el personaje
    Free = 'N',      // neutro: parado, caminando, agachado (puede actuar)
    Move = 'M',      // movimiento sin golpe: salto, carrera, dash, rodada
    Startup = 'S',   // golpe, antes de la primera caja de ataque
    Active = 'A',    // golpe con una caja de ataque viva
    Recovery = 'R',  // golpe, despues de la ultima caja de ataque
    Hit = 'H',       // reaccion a un golpe (aturdido)
    Guard = 'G',     // bloqueando (aturdido por bloqueo)
    Other = 'O',     // cualquier otra accion (burla, presentacion, etc.)
};

// Lo que se lee del objeto del personaje activo de un lado.
struct FdActor {
    bool valid = false;
    unsigned object = 0;  // direccion del objeto (0x8C......)
    unsigned char_id = 0, action = 0, prev_action = 0, anim = 0, timer = 0;
    unsigned mask = 0;        // cajas vivas: bits 0..5 (actor+0x39E) y bit 6 (actor+0x283 bit 4)
    unsigned contact = 0;     // actor+0x2B0
    unsigned stun_timer = 0;  // actor+0x582 (candidato a contador de aturdimiento, por confirmar)
    unsigned hitstop = 0;     // actor+0x57D: pausa por impacto que queda (6 golpe debil, 9 fuerte al atacante)
    int x = 0, y = 0;
    unsigned facing = 0;       // actor+0x8C: 0 mira a la izquierda, 2 a la derecha
    bool collision_off = false;  // actor+0x283 bit 4: la caja de empuje (7.a) no cuenta
    int box_x[7] = {}, box_y[7] = {};      // centro, en unidades de 2 pixeles desde el origen (y hacia arriba)
    unsigned box_w[7] = {}, box_h[7] = {}; // medio ancho y medio alto, en unidades de 2 pixeles
    unsigned box_id[7] = {};
    unsigned box_cat[7] = {};  // categoria del motor (tabla 0x8C12C114)
    bool attack_box = false;   // alguna caja viva puede golpear
    bool projectile = false;   // 0.9.15: ... y es de un proyectil suyo, no del personaje
    bool cpu = false;          // lo maneja la CPU (descriptor +0xDC bit 0x200)
    unsigned health = 0;
};

// Lectura del personaje activo de `side` (0 = P1). ram apunta a 0x8C000000 (16 MB).
FdActor kofxi_fd_read_actor(const unsigned char* ram, unsigned side);
// Clasificacion de un cuadro a partir de lo leido. `had_active` dice si el personaje venia en un
// golpe que ya tuvo caja de ataque (para distinguir arranque de recuperacion).
FdPhase kofxi_fd_classify(const FdActor& a, bool had_active);
bool kofxi_fd_is_attack_action(unsigned action);

// Seguimiento de golpes y ventaja, separado de la lectura para poder probarlo sin el juego.
struct FdMoveReport {
    unsigned side = 0, char_id = 0, action = 0;
    unsigned startup = 0;                 // cuadros antes del primer activo
    std::vector<unsigned> active;         // tramos activos (varios si el golpe tiene varias cajas)
    std::vector<unsigned> gaps;           // cuadros entre tramos activos
    unsigned recovery = 0;                // cuadros despues del ultimo activo
    unsigned pause = 0;                   // cuadros congelados por la pausa por impacto (no se suman)
    bool cancelled = false;               // termino en otro golpe (cancelacion)
    char result = '-';                    // 'H' golpe, 'G' bloqueo, '-' al aire
    unsigned stun = 0;                    // cuadros del rival en golpe o bloqueo
    bool has_adv = false;
    int adv = 0;                          // ventaja (+ el atacante actua antes)
    std::string text() const;
};

class FdTracker {
public:
    // Un cuadro: fases de los dos lados y lo leido. Devuelve los golpes que se cerraron.
    std::vector<FdMoveReport> step(const FdActor a[2], const FdPhase ph[2]);
    void reset();
    // El golpe abierto de ese lado ya tuvo caja de ataque y sigue siendo la misma accion (una accion nueva
    // despues del activo es una cancelacion: empieza en arranque).
    bool had_active(unsigned side, unsigned action) const {
        return mv_[side].open && mv_[side].seen_active && mv_[side].r.action == action;
    }
    // Pausa por impacto de este cuadro: el contador (actor+0x57D) quedo en mas de 0, o venia de mas de 0
    // (el ultimo cuadro de la cuenta tambien es pausa). Medido con Kyo: 89 al aire 4 activos, al conectar
    // 11 con la caja viva de los que 7 son pausa (contacto + 6 de cuenta).
    static bool frozen(unsigned prev, unsigned now) { return prev > 0 || now > 0; }
    bool frozen_now(unsigned side) const { return fz_[side]; }  // del ultimo step

private:
    struct Move {
        bool open = false, seen_active = false, waiting = false;
        FdMoveReport r;
        unsigned run = 0;          // largo del tramo actual (activo o no)
        bool in_active = false;
        unsigned wait = 0;         // cuadros esperando a que los dos queden libres
        bool atk_free = false, def_free = false, def_done = false;  // def_done: el rival ya salio
        unsigned atk_free_at = 0, def_free_at = 0, t = 0;
    } mv_[2];
    unsigned prev_hitstop_[2] = {0, 0};
    bool fz_[2] = {false, false};
    void close(unsigned side, std::vector<FdMoveReport>& out);
};

// ---- Medidor de cuadros en pantalla (paso 3) ----
// Como el de Street Fighter 6: empieza cuando alguno de los dos deja el neutro, una casilla por cuadro y
// lado con el color de la fase, no avanza mientras los dos estan en pausa por impacto y se detiene tras
// kFdMeterIdle cuadros con los dos en neutro (queda en pantalla hasta el golpe siguiente).
constexpr unsigned kFdMeterCells = 80;
constexpr unsigned kFdMeterIdle = 20;
struct FdMeterView {
    bool visible = false;     // hay una pelea y algo que mostrar
    unsigned count = 0;       // casillas usadas
    // Letra de la fase de cada casilla (FdPhase); en minuscula si ese lado estaba en pausa por impacto.
    char cell[2][kFdMeterCells] = {};
    // Ultimo golpe de cada lado: arranque (0 = sin dato), activo total, recuperacion, ventaja.
    bool has_move[2] = {false, false};
    unsigned startup[2] = {0, 0}, active[2] = {0, 0}, recovery[2] = {0, 0};
    char result[2] = {'-', '-'};  // 'H' golpe, 'G' bloqueo, '-' al aire
    bool has_adv[2] = {false, false};
    int adv[2] = {0, 0};
};
class FdMeter {
public:
    // Un cuadro de pelea: fases, pausas y los golpes que se cerraron en ese cuadro.
    void step(const FdPhase ph[2], const bool frozen[2], const std::vector<FdMoveReport>& closed);
    void out_of_fight() { v_.visible = false; recording_ = false; }
    const FdMeterView& view() const { return v_; }

private:
    FdMeterView v_;
    bool recording_ = false;
    unsigned idle_ = 0;
};

// ---- Visor de cajas (TRAINING > HITBOXES) ----
// Cajas en coordenadas del juego (640x480), ya con la camara (0x8C27CAA8: x del borde izquierdo, y de arriba)
// y la orientacion aplicadas. Mismo formato que el visor de PCSX2 de odabugs (kof-combo-hitboxes): centro y
// medio tamano en unidades de 2 pixeles, x hacia adelante, y hacia arriba.
enum class FdBoxKind : unsigned char { Hurt, Attack, Guard, Throw, Push };
struct FdBox {
    short x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    FdBoxKind kind = FdBoxKind::Hurt;
};
// 0.9.15 (como el port PS2): ademas de los dos personajes, los proyectiles y ayudantes de cada lado (`more`),
// cada uno con su cruz en el origen.
constexpr unsigned kFdMoreBoxes = 96, kFdMorePivots = 16;
struct FdBoxView {
    bool visible = false;
    unsigned count[2] = {0, 0};
    FdBox box[2][7];
    bool pivot[2] = {false, false};
    short pivot_x[2] = {0, 0}, pivot_y[2] = {0, 0};
    unsigned more = 0, more_pivots = 0;
    FdBox more_box[kFdMoreBoxes];
    short more_px[kFdMorePivots] = {}, more_py[kFdMorePivots] = {};
};
constexpr std::uint32_t kFdCamera = 0x27CAA8u;  // s16 x, s16 y (desde 0x8C000000)
FdBoxView kofxi_fd_boxes(const FdActor a[2], int cam_x, int cam_y);
// Agrega a `v` las cajas de los proyectiles de los dos lados (registro de 8 plazas por lado en equipo + 0x100).
void kofxi_fd_object_boxes(const unsigned char* ram, int cam_x, int cam_y, FdBoxView& v);
// Las acciones de presentacion y victoria del round (256, 263, 270; tambien al reponer PRACTICE).
bool kofxi_fd_is_round_pose(unsigned action);
// TRAINING > BOXES WITH PICTURE: las cajas del cuadro anterior, que es el que se ve (por defecto encendido).
void kofxi_hitbox_sync(bool on);
void kofxi_hitbox_enable(bool on);
FdBoxView kofxi_hitbox_view();  // copia para dibujar (cualquier hilo)

// Para el juego: se enciende una vez y se llama una vez por cuadro real sin red.
void kofxi_framedata_enable(const std::string& dir);
bool kofxi_framedata_enabled();
// Medidor en pantalla: se enciende desde F2 (OVERLAY > FRAME METER). Corre en el mismo punto que el
// registro (kofxi_framedata_frame) aunque el registro este apagado.
void kofxi_framemeter_enable(bool on);
// 0.9.16: el medidor y las cajas son del cuadro `now` (vblank) o de uno muy cercano; si no, estan congelados.
bool kofxi_framedata_current(std::uint64_t now);
bool kofxi_framedata_active();  // registro o medidor encendido: hay que llamar a kofxi_framedata_frame
FdMeterView kofxi_framemeter_view();  // copia para dibujar (cualquier hilo)
// held[lado]: botones apretados (activos en alto) de ese cuadro, o 0 si no se sabe.
void kofxi_framedata_frame(const unsigned char* ram, std::uint64_t frame, const std::uint16_t held[2]);
void kofxi_framedata_close();
