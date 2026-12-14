// Conexion previa al juego en red (fase 9.2): ver kofxi_net_lobby.cpp.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// KOFXI_NET pide anfitrion ("host") o invitado ("join=IP:PUERTO", o "join=code:XXXXXX" por internet).
bool kofxi_net_lobby_wanted();
// Saluda al otro lado, compara ejecutable y datos, y deja en session_dir las partidas guardadas del
// anfitrion (el anfitrion copia las suyas desde saves_dir). Reescribe KOFXI_NET para kofxi_net.cpp.
bool kofxi_net_lobby(const std::string& saves_dir, const std::string& session_dir, std::string& error);
// Cada mensaje de la sala tambien va a esta funcion (el menu NETPLAY lo muestra). Puede llamarse desde
// el hilo de la sala.
// Error de la ultima sala para el menu, en ingles (el `error` de kofxi_net_lobby va en castellano al log).
std::string kofxi_net_lobby_error_ui();
void kofxi_net_lobby_set_status(std::function<void(const std::string&)> fn);
// Linea de internet para el menu mientras el anfitrion espera (fase 10.2): "INTERNET CODE: QKE-FYS",
// el estado del servidor de partidas, o vacio. Puede llamarse desde cualquier hilo.
std::string kofxi_net_lobby_internet();
// Pide cortar la sala en curso (vuelve con error "cancelado").
void kofxi_net_lobby_cancel();
// Huella de ejecutable y datos de este PC (32 hex), la misma que la sala pasa en "fp=". Tarda ~0,2 s.
std::string kofxi_net_fingerprint();
// ---- Espectadores por internet (9.9.2, etapa 2) ----
// Anfitrion, en el proceso de la partida: consulta la sala del servidor (code/token que paso la sala en
// "mcode="/"mtok=") mientras dura la partida y entrega los espectadores que pidieron mirar.
void kofxi_net_watch_beacon_start(const std::string& code, const std::string& token);
void kofxi_net_watch_beacon_stop();  // cierra el codigo en el servidor (bloquea hasta ~4 s)
bool kofxi_net_watch_beacon_take(std::vector<std::string>& addrs, std::string& name);
std::string kofxi_net_watch_code();  // "ABC-DEF" mientras el codigo sirve; vacio si no
// Espectador: busca la partida por su codigo. Elige un puerto propio (port), mira su direccion publica
// por STUN y pide mirar; devuelve las direcciones del anfitrion. Bloquea unos segundos.
bool kofxi_net_watch_lookup(const std::string& code, const std::string& name, unsigned short& port,
                            std::vector<std::string>& addrs, std::string& host_name, std::string& error_en);
// Repite el ultimo pedido (si el anfitrion no abrio paso a tiempo).
bool kofxi_net_watch_repeat();
// IPv4 de este PC en la red local (sin 127.x ni 169.254.x), separadas por espacios.
std::string kofxi_net_local_ips();

// Anfitriones que esperan en la red local (fase 9.2b): responden a una difusion UDP en su puerto.
struct KofxiNetHost {
    std::string name;     // nombre del jugador anfitrion (o el de su PC)
    std::string address;  // "IP" (o "IP:PUERTO" si no es 7000)
    bool compatible = true;  // mismo ejecutable y mismos datos que este PC
};
// Pregunta por la red local y espera respuestas wait_ms milisegundos (bloquea; llamar en un hilo).
std::vector<KofxiNetHost> kofxi_net_discover(unsigned short port, int wait_ms);
// Nombre del jugador (fase 9.4): mayusculas, numeros, espacio, guion y punto, hasta 12 caracteres.
std::string kofxi_net_clean_name(const std::string& name);
// Nombre por defecto: el del PC (o PLAYER si no hay).
std::string kofxi_net_default_name();
// Retraso de entrada sugerido para un ping de ida y vuelta en ms (1..6 cuadros).
unsigned kofxi_net_suggest_delay(double rtt_ms);

// ---- Estado de arranque para el juego en red (fase 9.3): saves/netplay.state ----
// Es el estado de la maquina al llegar a la seleccion de personajes (el final del arranque rapido
// "prefix"). Cada PC lo guarda la primera vez y despues lo carga en vez de repetir el arranque. Solo
// vale para el mismo ejecutable, los mismos datos y las mismas partidas guardadas de la sesion: todo
// eso entra en la "clave". La sala compara la huella del estado de los dos PCs y solo se usa si
// coincide (si no, los dos arrancan normal y guardan uno nuevo, que sale igual en los dos).
// 2: el arranque termina con los dos lados en la seleccion y sin personajes elegidos (etapa 3b);
// los netplay.state anteriores se descartan solos.
// 3: creditos comunes (3d); 4: portatil, sin direcciones del proceso (3e); 5: dos huellas (3g);
// 6: la clave no incluye console.bin, que cambia al jugar (3h).
// 7: el estado de arranque parte siempre con 2 creditos (los de formato 6 traian los sobrantes
// de la flash offline y se descartan solos).
// 8: la 3j no logro fijar los creditos (el estado de formato 7 trae 7); se descarta solo.
// 9: en el formato 8 la bandera de credito quedaba en 2 y START no respondia.
constexpr unsigned kKofxiStateFormat = 10;  // 9.13: estado igual en Windows, Mac y Linux
struct KofxiStateInfo {
    unsigned format = 0;
    std::uint64_t key = 0, size = 0, frame = 0;
    std::uint64_t hash = 0;  // huella "comparable": la que se compara entre los dos PCs
    std::uint64_t full = 0;  // huella del archivo entero: solo para detectar un archivo danado
};
// Lee y valida el archivo (formato, clave y huella del archivo entero). Con payload != nullptr
// tambien devuelve el estado. Sin error: info.hash es la huella comparable.
bool kofxi_state_file_read(const std::string& path, std::uint64_t key, KofxiStateInfo& info,
                           std::vector<std::uint8_t>* payload, std::string& why);
// Escribe el archivo (a uno temporal y luego lo renombra). Devuelve la huella del contenido.
// agree: huella comparable (la calcula quien guarda; ver kofxi_state_agree_hash).
bool kofxi_state_file_write(const std::string& path, std::uint64_t key, std::uint64_t frame,
                            const std::vector<std::uint8_t>& payload, std::uint64_t agree, std::uint64_t& full);
