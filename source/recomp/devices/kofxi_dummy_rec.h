// Grabacion y reproduccion del muneco (TRAINING > RECORDING, despues de la 9.11).
//
// Con el boton de seleccion (moneda) del mando del jugador, en plena pelea, sin red y con DUMMY encendido:
//   - doble toque: listo para grabar (tu mando pasa al lado del muneco);
//   - un toque: graba. Si REC TYPE = REVERSAL, primero hay una cuenta 3, 2, 1, GO (como en KOF XIV/XV):
//     GO es el cuadro en que el muneco recupera el control;
//   - otro toque: para y guarda en la casilla; un toque sin grabar reproduce una casilla NORMAL.
// Las direcciones se guardan como adelante/atras respecto al rival.
//
// Casillas REVERSAL: se guardan hasta kPreRoll cuadros antes de GO (palanca, boton apretado y mantenido: el
// "button hold" de KOF) y lo que siga. Despues de bloquear, de un golpe o al levantarse (REVERSAL), el muneco
// reproduce la parte previa durante el aturdimiento de modo que GO caiga en su primer cuadro libre:
//   - el tiempo se aprende: cuanto duro la ultima recuperacion de ese tipo (por accion de entrada);
//   - si todavia no se sabe, o se acaba antes, mantiene el cuadro anterior a GO (boton mantenido) hasta poder
//     actuar, y ahi sigue desde GO.
// Al terminar avisa REVERSAL OK (el muneco paso a otra accion en los primeros cuadros) o REVERSAL MISSED.
#pragma once
#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "kofxi_framedata.h"

enum class RecState : unsigned char { Idle, Armed, Countdown, Recording, Playing };
enum class RevResult : unsigned char { None, Ok, Missed, AirReset, HitGround };

struct RecConfig {
    unsigned slot = 0;      // 0..3
    unsigned playback = 0;  // 0 una vez, 1 repetir, 2 casilla al azar, 3 al azar repitiendo
    unsigned reversal = 0;  // 0 no, 1 tras bloquear, 2 tras un golpe, 3 al levantarse, 4 todo
    bool hotkey = true;     // boton de seleccion para grabar y reproducir
    unsigned side = 1;      // lado del muneco que graba y reproduce (0 = P1, 1 = P2)
    unsigned rec_type = 0;  // tipo de la proxima grabacion: 0 NORMAL, 1 REVERSAL
    unsigned countdown = 3; // segundos de cuenta antes de GO (0..5)
    int offset = 0;         // ajuste fino del reversal en cuadros (-5..5; + = mas tarde)
    unsigned align = 0;     // REVERSAL: 0 AUTO (el ancla es la ultima pulsacion del movimiento), 1 GO (tal como se grabo)
    bool allowed = false;   // sin red ni repeticion
};

class DummyRec {
public:
    static constexpr unsigned kSlots = 4;
    static constexpr unsigned kMaxFrames = 60 * 60;  // un minuto por casilla
    static constexpr unsigned kTapWindow = 15;       // cuadros para el doble toque
    static constexpr unsigned kPreRoll = 30;         // cuadros antes de GO que se guardan
    static constexpr unsigned kPreMax = 90;          // parte previa maxima antes del ancla (cargas)
    static constexpr unsigned kGap = 12;             // cuadros en neutro que cierran el movimiento (ALIGN AUTO)
    static constexpr unsigned kCheck = 8;            // cuadros tras GO para decidir OK / MISSED
    static constexpr unsigned kWakeAction = 298;     // levantarse del suelo (registros del 5-dic-2026)
    // Botones internos (activos en alto): los del mando DC, pero izquierda/derecha pasan a ser atras/adelante.
    static constexpr std::uint16_t kBack = 1u << 6, kFwd = 1u << 7;
    static constexpr std::uint16_t kAttackButtons = 0x0707u;  // C B A y Z Y X (sin START ni moneda)

    struct Slot {
        std::vector<std::uint16_t> frames;
        bool reversal = false;  // casilla REVERSAL (tiene GO)
        unsigned go = 0;        // indice del cuadro GO (para NORMAL: primer boton)
        bool empty() const { return frames.empty(); }
        void clear() { frames.clear(); reversal = false; go = 0; }
    };

    void configure(const RecConfig& c);
    bool hotkey(bool pressed, bool fight);
    void cmd_record();
    void cmd_play();
    void cmd_stop();
    void cmd_clear();
    void after_load();  // se cargo un estado: se olvida lo que seguia (no las casillas ni lo aprendido)
    void step(const FdActor a[2], bool fight, const std::uint16_t in[2]);

    bool overriding() const { return override_; }
    std::uint16_t output() const { return out_; }
    bool wants_swap() const {
        return c_.allowed && c_.side == 1 &&
               (state_ == RecState::Armed || state_ == RecState::Countdown || state_ == RecState::Recording);
    }
    RecState state() const { return state_; }
    unsigned rec_frames() const { return static_cast<unsigned>(rec_.size()); }
    unsigned play_slot() const { return play_slot_; }
    unsigned side() const { return c_.side; }
    bool recording_reversal() const { return rec_reversal_; }
    unsigned countdown_left() const { return cd_left_; }   // cuadros que faltan para GO (Countdown)
    unsigned since_go() const { return go_seen_ ? static_cast<unsigned>(rec_.size()) - rec_go_ : 0; }
    RevResult rev_result() const { return result_; }
    int rev_late() const { return late_; }            // 1 = primer cuadro libre
    unsigned rev_action() const { return res_action_; }
    // Aturdido: bloqueo (41 de pie, 49 agachado; las poses de guardia 39/40/42/47/48/50 son libres), golpe, caida
    // y levantarse (296..399). Registro del 5-dic-2026.
    static bool stunned(unsigned action) { return action == 41 || action == 49 || (action >= 296 && action < 400); }
    // Ancla de un movimiento (ALIGN AUTO): ultima pulsacion nueva antes de kGap cuadros en neutro.
    static unsigned anchor_of(const std::vector<std::uint16_t>& f);
    unsigned rev_result_ttl() const { return result_ttl_; }

    std::array<Slot, kSlots> slots;
    bool dirty = false;

    static std::uint16_t to_rel(std::uint16_t abs_high, bool rival_right);
    static std::uint16_t to_abs(std::uint16_t rel, bool rival_right);
    static unsigned first_button(const std::vector<std::uint16_t>& s);

private:
    void single_tap();
    void double_tap();
    void start_play(unsigned from, bool once);
    void start_record();
    void stop_record();
    unsigned pick_slot(bool reversal);
    bool rev_enabled(unsigned kind) const;
    RecConfig c_;
    RecState state_ = RecState::Idle;
    std::vector<std::uint16_t> rec_;
    bool rec_reversal_ = false;
    unsigned cd_left_ = 0;
    bool go_seen_ = false;
    unsigned rec_go_ = 0;
    unsigned play_slot_ = 0, play_idx_ = 0;
    bool play_once_ = false;
    bool override_ = false;
    std::uint16_t out_ = 0;
    bool prev_pressed_ = false;
    unsigned tap_age_ = 0;
    bool tap_pending_ = false;
    bool want_play_ = false;
    // reversal: seguimiento desde el contacto (o desde que empieza a levantarse)
    bool trk_on_ = false;
    unsigned trk_kind_ = 0;        // 1 bloqueo, 2 golpe, 3 levantarse
    std::uint32_t trk_key_ = 0;
    unsigned trk_slot_ = 0;
    int trk_t_ = 0;                // pasos desde el contacto
    int trk_L_ = -1;               // duracion aprendida (-1 = no se sabe)
    int trk_D_ = -1;               // paso en que se vio libre
    int trk_ta_ = -1;              // paso en que se entrega el ancla
    bool trk_stun_ = false;        // ya se lo vio aturdido (bloqueo 41/49, golpe o pausa)
    bool trk_lead_ = false;        // ya se entrego el cuadro neutro previo (primera vez)
    bool rev_play_ = false;        // la reproduccion en curso es un reversal
    std::unordered_map<std::uint32_t, int> learned_;
    RevResult result_ = RevResult::None;
    unsigned result_ttl_ = 0;
    int late_ = 0;
    unsigned watch_ = 0;           // tras salir: cuadros en que un golpe dice AIR RESET / HIT ON GROUND
    int ground_y_ = 0;             // altura al quedar libre (en el suelo)
    unsigned res_action_ = 0;
    unsigned prev_hitstop_ = 0;
    unsigned prev_action_ = 0;
    std::uint32_t rng_ = 0x9E3779B9u;
};
