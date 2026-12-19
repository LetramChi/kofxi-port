// Espectadores en red (fase 9.9.2): un tercer PC mira la partida conectado al anfitrion.
//
// No usa GekkoNet: el anfitrion manda al espectador el estado del juego en un cuadro (comprimido,
// el mismo formato de las repeticiones) y despues las entradas confirmadas de los dos jugadores con
// la huella de cada cuadro. El espectador lo reproduce como una repeticion en red que va creciendo,
// unos 2 segundos atras, y comprueba cuadro a cuadro que va igual.
//
// Todo viaja por UDP con paquetes "KXS1" por el mismo puerto de la partida (7000 en el anfitrion);
// kofxi_net los separa de los de GekkoNet.
#pragma once
#include <cstdint>
#include <functional>
#include <string>

struct GekkoNetAdapter;
namespace dream { class System; }

// ---- anfitrion (dentro de la sesion en red, kofxi_net.cpp) ----
struct KofxiSpectHostSource {
    // Entrada (p1 | p2 << 16) y huella del cuadro f ya confirmado; false si no hay.
    std::function<bool(int frame, std::uint32_t& input, std::uint32_t& hash)> frame;
    // Ultimo cuadro confirmado (las entradas de los dos ya no cambian), o -1.
    std::function<int()> confirmed;
    // Huella del final del cuadro f tal como esta ahora (puede cambiar con un rollback); 0 si no hay.
    std::function<std::uint32_t(int frame)> trace_now;
    // Estado del enlace con el rival (9.9.2, etapa 2): ultimo ping en ms y segundos sin recibir nada.
    // La descarga de un espectador por internet se frena si el ping sube: la partida va primero.
    std::function<void(double& ping_ms, double& silent_s)> link;
};
void kofxi_spect_host_init(GekkoNetAdapter* adapter, const std::string& fingerprint, const std::string& name_p1,
                           const std::string& name_p2, KofxiSpectHostSource source);
// Paquete recibido por el puerto de la partida: true si era de un espectador (ya atendido).
bool kofxi_spect_host_packet(const void* addr, unsigned addr_len, const unsigned char* data, unsigned len);
// Inicio de un cuadro real de la sesion (nunca al re-simular): `frame` es el cuadro que va a avanzar.
// Aqui se toma el estado para un espectador nuevo y se manda lo pendiente.
void kofxi_spect_host_frame(dream::System& sys, int frame, bool session_started);
// 0.9.26: set nuevo en la misma sesion: los espectadores vuelven a entrar con un estado nuevo.
void kofxi_spect_host_newset(unsigned why = 0);  // why: 0 set nuevo, 1 vuelta a la seleccion
unsigned kofxi_spect_host_count();
// Ultimo espectador que entro y hace cuanto (segundos); vacio si ninguno.
std::string kofxi_spect_host_last_join(double& seconds_ago);
void kofxi_spect_host_shutdown();
void kofxi_spect_host_report();

// ---- espectador (proceso sin red; la partida se ve como una repeticion en vivo) ----
struct KofxiSpectStatus {
    int phase = 0;  // 0 nada, 1 conectando, 2 descargando, 3 mirando, 4 terminado, 5 error
    unsigned percent = 0;
    std::string line;     // para el menu (ingles)
    std::string p1, p2;
    unsigned behind_frames = 0;  // cuadros que lleva atras del anfitrion
};
// host: "IP" o "IP:PUERTO" (7000 por defecto). Arranca un hilo; false si ya habia uno o la direccion no sirve.
bool kofxi_spect_watch_start(const std::string& host, const std::string& name, std::string& error);
void kofxi_spect_watch_stop();
KofxiSpectStatus kofxi_spect_watch_status();
bool kofxi_spect_watching();
