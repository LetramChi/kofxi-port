// Juego en red con rollback (fase 9.1): GekkoNet sobre el anillo de estados de kofxi_state.cpp.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace dream { class System; }
namespace dream::sh4 { struct Ctx; }

// Entradas de los dos jugadores que decide la sesion (las leen los mandos de register_devices).
extern bool g_kofxi_net_inputs_on;
extern std::uint16_t g_kofxi_net_inputs[2];

// KOFXI_NET definido: el punto de cuadro lo maneja la sesion de red.
bool kofxi_net_on();
// Cuadro re-simulado por un rollback de la red (no se dibuja ni suena).
bool kofxi_net_resim();
// Marcas del anfitrion para el rastro: 4 menu abierto, 8 ventana sin foco o cambiando de modo.
void kofxi_net_host_flags(unsigned flags);
// Tiempos acumulados (us) para el desglose por cuadro de kofxi_frameprof: esperas al rival, rollbacks
// (cargas, re-simulacion y sus guardados) y guardados normales.
void kofxi_net_prof_totals(double& stall_us, double& rollback_us, double& save_us);
// Arranque a toda velocidad hasta la seleccion de personajes (sin esperar entre cuadros).
bool kofxi_net_fast_forward();
bool kofxi_net_audio_muted();
void kofxi_net_frame_point(dream::sh4::Ctx& c, dream::System& sys);
void kofxi_net_report();
void kofxi_net_linger(int ms);
// Cierre de la sesion: espera las ultimas entradas, escribe el resumen y las entradas (una vez).
void kofxi_net_finish();
unsigned kofxi_net_unconfirmed_tail();
// Tiempo que el ritmo de cuadros debe esperar de mas para no adelantarse al rival (y lo pone a 0).
long long kofxi_net_take_pace_debt_ns();
// Estado para el menu y la linea en pantalla (fase 9.3).
struct KofxiNetStatus {
    bool active = false;       // sesion de red en este proceso (no la prueba "solo")
    bool prefix = false;       // corriendo el arranque hasta la seleccion
    bool started = false;      // conectados y jugando
    bool waiting = false;      // esperando al rival en este momento
    bool remote_gone = false;  // el rival se desconecto
    int remote_reason = 0;     // 1 se perdio la conexion, 2 el rival salio (LEAVE), 3 cerro el juego, 4 fin de set sin revancha, 5 NEW SET (0.9.25)
    bool unstable = false;     // no llegan datos del rival desde hace un rato
    unsigned unstable_left = 0;  // segundos que quedan antes de darlo por desconectado
    bool recovered = false;    // la conexion volvio hace menos de 2,5 s
    bool desync = false;       // los dos lados dejaron de coincidir
    int player = 0;            // 1 o 2
    unsigned delay = 0, window = 0, ping = 0, last_rollback = 0;
    unsigned rival_delay = 0;  // retraso del control del rival (fase 10.3: cada uno puede cambiar el suyo)
    bool delay_auto = false;   // 0.9.17: el retraso propio lo ajusta el ping al empezar cada pelea y en cada KO
    // 0.9.17: cortes de la conexion durante las peleas: esperas de 0,1 s o mas a las entradas del rival y
    // huecos de 3 cuadros o mas entre sus paquetes (lo que deja una conexion mala o un "lag switch").
    unsigned long long long_waits = 0, input_gaps = 0;
    unsigned longest_wait_ms = 0, longest_gap_frames = 0;
    unsigned long long rollbacks = 0, desync_frame = 0;
    char peer[64] = {};
    char name[32] = {}, peer_name[32] = {};  // nombres de los jugadores (fase 9.4, hasta 24); vacio si no hay
    bool fighting = false;                   // en plena pelea: hay sitio bajo CHALLENGER para los nombres
    unsigned char side_mode[2] = {};         // lados de la escena: 1 humano (si solo uno, juega contra la CPU)
    unsigned wins[2] = {0, 0};               // victorias de P1 y P2 en peleas versus de esta sesion
    // 0.9.20: sets y racha. ft: 0 casual, o 3 / 5 / 10 (lo elige el anfitrion). score: lo que se muestra (las
    // victorias del set en curso; en casual, las de la sesion). sets: sets ganados. streak: victorias seguidas.
    unsigned ft = 0, score[2] = {0, 0}, sets[2] = {0, 0}, streak[2] = {0, 0};
    // Ultima pelea versus terminada, para el aviso del centro: event_id sube con cada una.
    unsigned event_id = 0, event_streak = 0, event_score[2] = {0, 0};
    int event_winner = -1;
    bool event_set_won = false;
    // 0.9.24: el rival esta escribiendo en el chat / tiene el chat apagado (Netplay Info > Chat OFF).
    bool peer_typing = false, peer_chat_off = false;
    // Detalle para la linea FULL (fase 9.4b): variacion del ping, rollback maximo y promedio, envio.
    unsigned jitter = 0, rb_max = 0;
    float rb_avg = 0, kb_up = 0;
    // Espectadores (9.9.2, solo el anfitrion los recibe): cuantos miran y quien acaba de entrar (unos 4 s).
    unsigned spectators = 0;
    char spectator_joined[32] = {};
    char watch_code[8] = {};  // codigo para mirar por internet ("ABC-DEF"), vacio si no hay
    // 0.9.25: fin de set (SET OVER). endset_open mientras se elige; endset_result: 0 eligiendo, 1 NEW SET (con
    // endset_next_ft), 2 terminado (endset_why: 1 salio este jugador, 2 salio el rival, 3 nadie confirmo a tiempo,
    // 4 se corto la conexion). mine / theirs: 0 nada, 1 NEW SET, 2 LEAVE. proposer: quien cambio el formato (0 nadie,
    // 1 yo, 2 el rival). hist: ganador de cada pelea del set (0 P1, 1 P2).
    bool endset_open = false;
    int endset_result = 0, endset_why = 0, endset_proposer = 0, endset_winner = -1;
    unsigned endset_left = 0, endset_ft = 0, endset_next_ft = 0, endset_set_ft = 0, endset_mine = 0, endset_theirs = 0;
    unsigned endset_score[2] = {0, 0}, endset_hist_n = 0;
    unsigned char endset_hist[64] = {};
    // 0.9.26: NEW SET en la misma sesion: endset_starting mientras se espera el cuadro del set nuevo; newset_count
    // sube en 1 con cada set nuevo hecho asi (para el cartel SET n).
    bool endset_starting = false;
    unsigned newset_count = 0;
    // 0.9.26: BACK TO SELECT. can_back_select: se puede pedir ahora; backselect_count sube
    // en 1 cada vez que los dos vuelven a la seleccion asi (para el aviso).
    bool can_back_select = false;
    unsigned backselect_count = 0;
    unsigned backselect_side = 0;  // 0.9.26.1: quien lo pidio la ultima vez: 1 P1, 2 P2, 3 los dos
};
bool kofxi_net_status(KofxiNetStatus& out);

// 0.9.25: fin de set. 1 NEW SET (o quitarlo), 2 LEAVE, 3 / 4 formato siguiente / anterior para el proximo set
// (FT3, FT5, FT10, CASUAL). Sin efecto si la votacion no esta abierta o ya se decidio.
void kofxi_net_endset_action(int action);

// 0.9.26: BACK TO SELECT (0.9.26.1: cualquiera de los dos jugadores): los dos vuelven a la seleccion de personajes; el marcador del set sigue
// y la pelea en curso no cuenta. false si ahora no se puede.
bool kofxi_net_back_to_select();
// Pruebas (banco de red): abre la votacion como si P1 hubiera ganado un FT5 por 5 - 3.
void kofxi_net_endset_test_open();

// Cambia el retraso del control propio durante la partida (fase 10.3), 0-6. Se aplica en el cuadro
// siguiente y se avisa al rival; puede llamarse desde cualquier hilo.
void kofxi_net_set_local_delay(unsigned delay);

// 0.9.21 (pruebas): si no es nulo, el resumen del estado que se compara con el rival cada 120 cuadros sale de aqui
// en vez de la memoria del juego. Lo usa el banco de prueba de la red, que no tiene juego.
extern std::uint32_t (*g_kofxi_net_checksum_hook)(int frame);

// 0.9.22: reconexion. Lo que hace falta para volver a encontrarse con el mismo rival tras un corte: la clave de
// la sesion (hex), su direccion, y el marcador / set / racha que siguen. false si no hubo partida con un rival.
bool kofxi_net_resume_info(std::string& key_hex, std::string& peer, std::string& carry, unsigned short& port);
// Cierre de la sesion antes de reconectar: como kofxi_net_finish, pero deja el puerto del router abierto (lo
// quitara la sesion nueva) y suelta el puerto UDP para la sala.
void kofxi_net_finish_for_resume();

// 0.9.20: chat de la partida (cifrado como el resto; los espectadores no lo reciben). Hasta kKofxiChatMax caracteres
// ASCII (0.9.25: 100; antes 48).
constexpr unsigned kKofxiChatMax = 100;
struct KofxiChatLine {
    int side = 0;        // 0 P1, 1 P2: quien lo escribio
    std::string name, text;
};
void kofxi_net_chat_send(const std::string& text);
// Lineas nuevas desde la ultima llamada (las propias y las del rival), en orden. side -1: aviso del programa (un
// mensaje propio que no llego tras 10 s de reintentos).
std::vector<KofxiChatLine> kofxi_net_chat_take();
// 0.9.24: lo que ve el rival de este lado: si se esta escribiendo y si el chat esta apagado. Se manda al cambiar
// y cada segundo (paquete 'S'); "escribiendo" se borra solo si deja de llegar.
void kofxi_net_chat_state(bool typing, bool chat_off);
// Texto corto del informe de cortes para el final de la partida (en ingles): vacio si no hubo nada que contar.
std::string kofxi_net_gaps_text(const KofxiNetStatus& s);

// Aviso de despedida al rival (fase 9.1): 1 salio de la partida (LEAVE), 2 cerro el juego.
// Se manda una sola vez; kofxi_net_finish lo manda con 2 si nadie lo mando antes.
void kofxi_net_goodbye(int reason);

// El anfitrion (ventana) registra que hacer mientras se espera a la red: presentar y atender eventos.
void kofxi_net_set_host_wait(std::function<void()> fn);
