#pragma once
// Repeticiones de peleas (fase 11), sin red y en red.
//
// Cada pelea se graba sola en replays/: el estado del juego al empezar la pelea (estado portatil,
// comprimido), los botones de los dos jugadores y una huella de la memoria por cuadro para comprobar
// al reproducir que todo va igual.
//   - Sin red los botones se graban en cada vblank, donde el host los entrega al juego.
//   - En red se usan las entradas confirmadas de GekkoNet por cuadro del juego (las mismas que
//     aplico la sesion) y sus huellas, que ya quedaron corregidas por los rollbacks.
// Al reproducir se guarda la partida en curso, se carga la pelea y al terminar se vuelve al mismo
// punto. Mientras tanto no se escribe nada en la memoria de la placa del jugador.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace dream { class System; }

struct KofxiReplayEntry {
    std::string path;
    std::string when;   // "30/11 11:20"
    std::string kind;   // "NET", "VS" o "CPU"
    std::string p1, p2;
    std::string team1, team2;
    std::string version;
    std::uint32_t frames = 0;
    int winner = 0;  // 0.9.16: 1 o 2; 0 si no se sabe (repeticiones anteriores)
    // 0.9.25: peleas en red de un set (o de una sesion casual): el mismo set_id en todas, el formato (0 casual), el
    // numero de pelea y el marcador antes de ella. set_id 0: sin set (sin red o repeticiones anteriores).
    std::uint32_t set_id = 0;
    unsigned set_ft = 0, set_fight = 0, set_score[2] = {0, 0};
};

struct KofxiReplayStatus {
    bool playing = false;  // tambien mientras espera empezar o volver
    bool paused = false;
    bool skipping = false;
    bool seeking = false;  // 0.9.16: yendo a otro cuadro (atras, adelante o al inicio)
    bool desync = false;
    unsigned speed = 1;
    std::uint32_t frame = 0, frames = 0;  // cuadros del juego (60 por segundo)
    std::uint32_t desync_frame = 0;
    std::string kind, p1, p2;
    // Ultimos cambios de botones de cada lado (bits activos en 1) y cuantos cuadros duro cada uno.
    std::vector<std::pair<std::uint16_t, std::uint32_t>> history[2];
    // Mensaje para mostrar unos segundos (error al empezar, grabacion descartada...), con su numero.
    std::string message;
    std::uint32_t message_id = 0;
    std::uint32_t rec_id = 0;  // 0.9.16: cambia al empezar a grabar una pelea (aviso REC)
    // TAKE OVER (despues de la 9.11): el jugador maneja un lado desde un punto de la repeticion.
    bool takeover = false;
    unsigned takeover_side = 0;   // 0 = P1, 1 = P2
    unsigned takeover_other = 0;  // otro lado: 0 sigue la repeticion, 1 muneco, 2 segundo mando
    // Verificacion (--verificar-replays): cuantas hay, cual va y cuantas se separaron.
    std::uint32_t verify_total = 0, verify_index = 0, verify_bad = 0;
};

// Configuracion (boot_main): carpeta, version y si se graba.
void kofxi_replay_configure(const std::string& dir, const std::string& version, bool record);
// SAVE REPLAYS del menu: apagado no graba nada (sin red ni en red). Se puede llamar desde la ventana.
void kofxi_replay_set_record(bool on);
// Espera a que terminen de escribirse las repeticiones pendientes (al salir), hasta `ms`.
void kofxi_replay_shutdown(int ms);

// Verificacion (9.9b): reproduce todas las .kxr de `dir` (vacio: la carpeta configurada) a toda
// velocidad, sin grabar, y escribe logs/verificacion-replays.txt. Empieza en el proximo punto de cuadro.
bool kofxi_replay_verify_start(const std::string& dir);
void kofxi_replay_verify_abort();  // termina ya (las que faltan quedan sin verificar)
bool kofxi_replay_verifying();
// true cuando termino; exit_code 0 si todas son iguales, 1 si alguna se separa o no se pudo verificar.
bool kofxi_replay_verify_finished(int& exit_code);

// Punto de cuadro real sin red (kofxi_idle): graba, o empieza/sigue/termina una reproduccion.
// Puede no volver (carga un estado y salta al punto de cuadro).
void kofxi_replay_frame_point(dream::System& sys);

// Vblank sin red (boot_main), en los mismos lugares donde el host entrega los botones al juego:
// primero P2 (antes del maple) y despues P1. Graba, o los reemplaza por los de la repeticion.
void kofxi_replay_vblank_p2(std::uint64_t vblank, std::uint16_t& buttons);
void kofxi_replay_vblank_p1(std::uint64_t vblank, std::uint16_t& buttons);

// Red (kofxi_net, solo en cuadros reales, nunca al re-simular).
void kofxi_replay_net_begin(dream::System& sys, int frame, std::uint32_t trace_at_start, unsigned my_side,
                            const std::string& name_p1, const std::string& name_p2);
void kofxi_replay_net_end(int frame);
// 0.9.25: el set de la pelea que va a empezar (antes de kofxi_replay_net_begin): identificador, formato (0 casual),
// numero de pelea en el set y marcador antes de ella.
void kofxi_replay_net_set_tag(std::uint32_t set_id, unsigned ft, unsigned fight, unsigned score_p1, unsigned score_p2);
// Pelea terminada (o sesion cortada) esperando a que se confirmen sus cuadros: [from, to].
bool kofxi_replay_net_pending(int& from, int& to);
// Entradas confirmadas (p1 | p2 << 16) y huellas desde `from` hasta `to`.
// start_trace: rastro confirmado del cuadro anterior al inicio (= el estado guardado al empezar).
// 0.9.16: los personajes ya aparecieron en la pelea (la grabacion empieza ahi, no con la intro del escenario).
bool kofxi_replay_fighters_present(const unsigned char* ram);
// 0.9.16: en cada cuadro de la pelea en red que avanza por primera vez (no en un rollback): guarda una foto de la
// memoria cada kofxi_replay_key_every cuadros. `trace_before` es el rastro del cuadro anterior en ese momento; al
// cerrar la grabacion la foto se queda solo si coincide con el rastro confirmado (si no, un rollback la corrigio).
void kofxi_replay_net_key(dream::System& sys, int frame, std::uint32_t trace_before);
void kofxi_replay_net_finish(const std::vector<std::uint32_t>& inputs, const std::vector<std::uint32_t>& traces,
                             std::uint32_t start_trace = 0);
// Fin de la sesion: la pelea en curso termina en `last_frame`.
void kofxi_replay_net_session_end(int last_frame);

// Lista para el menu (mas nuevas primero).
std::vector<KofxiReplayEntry> kofxi_replay_list();
// Pide reproducir un archivo; empieza en el proximo cuadro del juego. false + motivo si no se puede.
bool kofxi_replay_play(const std::string& path, std::string& error);
void kofxi_replay_stop();
void kofxi_replay_toggle_pause();
void kofxi_replay_step();
void kofxi_replay_change_speed(int delta);
// 0.9.16: NEXT KO (antes NEXT ROUND; KOF XI no tiene rounds): avanza rapido hasta que cae el siguiente personaje.
void kofxi_replay_skip_round();
// 0.9.16: va `frames` cuadros adelante o atras (atras carga el estado guardado mas cercano y avanza rapido; la
// pausa se mantiene). Reiniciar vuelve al primer cuadro.
void kofxi_replay_seek(int frames);
void kofxi_replay_restart();

bool kofxi_replay_playing();

// TAKE OVER (despues de la 9.11): desde una repeticion local o de red (no en vivo), el jugador toma un lado.
// Se guarda el estado en ese cuadro (punto de batalla): RETRY vuelve a el sin salir, RESUME lo carga y la
// repeticion sigue desde ahi. other: 0 el otro lado sigue la repeticion, 1 muneco, 2 segundo mando.
bool kofxi_replay_takeover(unsigned side, unsigned other);
void kofxi_replay_takeover_retry();
void kofxi_replay_takeover_resume();
bool kofxi_replay_in_takeover();
unsigned kofxi_replay_takeover_side();
unsigned kofxi_replay_takeover_other();

// Punto de batalla en una pelea propia sin red (TRAINING): guardar o volver. Se cumple en el proximo punto
// de cuadro; volver descarta la repeticion que se estaba grabando. Mientras hay un pedido o se acaba de
// volver, el run-ahead se apaga un momento (kofxi_point_busy).
enum class KofxiPoint { Save, Load };
void kofxi_point_request(KofxiPoint what);
bool kofxi_point_has();
bool kofxi_point_busy();
// Ultimo resultado para mostrar: 0 nada, 1 guardado, 2 cargado, 3 no hay punto; con su numero.
unsigned kofxi_point_event(std::uint32_t& id);
// Se llama despues de cargar un estado (punto o TAKE OVER), para que el muneco olvide lo que seguia.
void kofxi_replay_set_load_hook(void (*hook)());
// En el vblank: true mientras este en pausa (sin un paso pendiente).
bool kofxi_replay_hold_vblank();
// 0 = sin freno (saltando al round siguiente), si no x1, x2 o x4.
unsigned kofxi_replay_speed_now();
// Presentar este vblank (a x2/x4 se presenta uno de cada 2/4; saltando, ninguno).
bool kofxi_replay_should_present(std::uint64_t vblank);
bool kofxi_replay_quiet();
KofxiReplayStatus kofxi_replay_status();

// Para los paneles laterales (9.9.3): la pelea que muestra la RAM. in_fight: la escena es una pelea;
// cpu[lado]: ese lado lo juega la CPU; team[lado][i]: nombre del personaje (vacio si el id no es de uno).
struct KofxiFightView {
    bool in_fight = false;
    bool cpu[2] = {false, false};
    std::string team[2][3];
    int leader[2] = {-1, -1};  // miembro lider de cada equipo (0..2), -1 si no se sabe
    // 9.13: team[][] va en el orden de pelea (antes, en el orden en que se eligieron); leader, on_screen y ko
    // siguen ese mismo orden. on_screen -1: no se sabe.
    bool ko[2][3] = {};
    int on_screen[2] = {-1, -1};
};
KofxiFightView kofxi_fight_view(const unsigned char* ram);

// Historial de botones de la pelea propia en curso, sin red (9.9.3): contra otra persona o contra la CPU.
// active: hay botones que mostrar (en todo momento desde despues de la 9.11; se limpia al empezar cada
// pelea); cpu[lado]: en la pelea, ese lado lo juega la CPU (no tiene botones que mostrar).
struct KofxiLiveInput {
    bool active = false;
    bool cpu[2] = {false, false};
    std::vector<std::pair<std::uint16_t, std::uint32_t>> history[2];  // mas nuevo primero
};
KofxiLiveInput kofxi_live_input();
// Historial en red: una vez por cuadro confirmado, con los botones de P1 y P2 de ese cuadro (activos en
// bajo, como llegan al vblank). fight: la escena es una pelea; cpuN: ese lado lo juega la CPU.
void kofxi_live_input_net(std::uint16_t p1, std::uint16_t p2, bool fight, bool cpu1, bool cpu2);
void kofxi_live_input_reset();

// Bufer ya preparado para un estado completo (~27 MB): evita el tiron de pedir memoria nueva en pleno
// cuadro. Puede venir vacio si no queda ninguno. Devolverlo al terminar (cualquier hilo).
std::vector<std::uint8_t> kofxi_replay_state_buffer();
void kofxi_replay_state_buffer_return(std::vector<std::uint8_t>&& b);

// ---- Repeticion en vivo (espectadores, 9.9.2) ----
// Una repeticion en red que va creciendo: el estado y los cuadros llegan desde otro hilo
// (kofxi_spectate). Empieza cuando hay unos 2 s de cuadros y va unos 2 s atras: si se atrasa mas
// (al entrar, o tras un corte) va a x2/x4 hasta volver a ese margen, y si se queda sin cuadros espera.
// Las tres se pueden llamar desde cualquier hilo.
struct KofxiReplayFile;
bool kofxi_replay_live_begin(KofxiReplayFile&& f);
void kofxi_replay_live_feed(const std::vector<std::uint32_t>& inputs, const std::vector<std::uint32_t>& hashes);
void kofxi_replay_live_end();  // no llegan mas cuadros: se ve hasta el ultimo y se vuelve al juego
// 0 sin vivo, 1 esperando el margen, 2 reproduciendo, 3 terminada (el jugador salio, se acabo o fallo).
int kofxi_replay_live_state();
// Cuadros recibidos que faltan por ver.
std::uint32_t kofxi_replay_live_buffered();
bool kofxi_replay_live_desync();

// La memoria de la placa se escribe al disco con la del jugador, nunca con la de una repeticion.
bool kofxi_replay_flash_suspended();
// Copia de la memoria del sistema (console.bin) tomada al empezar a reproducir; vacia si no hay.
const std::vector<std::uint8_t>& kofxi_replay_flash_backup();

// Huella de 1/16 de la memoria principal: la misma de la red (kofxi_net, trace_put).
std::uint32_t kofxi_replay_ram_hash(const unsigned char* ram, std::int64_t frame, unsigned set);

// Formato (expuesto para las pruebas).
struct KofxiReplayFile {
    std::uint8_t kind = 0;  // 0 sin red, 1 en red
    std::vector<std::pair<std::string, std::string>> meta;
    std::vector<std::uint8_t> state;
    std::vector<std::uint8_t> snap, cheats;  // estructuras crudas (KofxiInputSnap, CheatRuntime)
    std::uint64_t vbase = 0;
    std::int64_t f0 = 0;
    std::vector<std::uint32_t> inputs, hashes;
    // 0.9.16 (formato 2): fotos de la memoria principal cada kofxi_replay_key_every cuadros, para que una version
    // que simula distinto se corrija sola. `k` es el cuadro de la repeticion (el mismo indice que P.k al
    // reproducir) y `packed` las paginas de 4 KB de la memoria que cambiaron desde el estado inicial (con su mapa),
    // comprimidas.
    struct Key {
        std::uint32_t k = 0;
        std::vector<std::uint8_t> packed;
    };
    std::vector<Key> keys;
};
constexpr std::uint32_t kofxi_replay_key_every = 300;  // 5 s
bool kofxi_replay_write_file(const std::string& path, const KofxiReplayFile& f, std::string& error);
bool kofxi_replay_read_file(const std::string& path, KofxiReplayFile& f, bool header_only, std::string& error);
