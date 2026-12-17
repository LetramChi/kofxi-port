// 0.9.19: si el juego se cierra solo, que quede escrito que paso, en los tres sistemas.
//   - logs/crash.txt: la falla, la version, el cuadro y la escena, la pila (Linux y macOS) y los ultimos inputs de
//     los dos jugadores con su escena, para tratar de reproducirla. En Windows va junto a logs/crash.dmp.
//   - logs/startup.log tambien en Linux y macOS (antes solo en Windows): lo que el juego escribe en la consola.
//     Con una terminal abierta (el KOF_XI.command de Mac) se sigue viendo ahi y ademas queda en el archivo.
// No toca la simulacion (no esta en KOFXI_SIM_ID): solo anota y escribe.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace kofxi {

// Botones del jugador `side` en el cuadro actual (activos en alto), y fin del cuadro con la firma de la escena
// (kofxi_match_signature). Se guarda un cambio cada vez que algo varia; los ultimos 32768 cambios.
void crash_note_input(unsigned side, std::uint16_t held);
void crash_note_frame(std::uint32_t scene_sig);

// Escribe el informe (cabecera, falla y los inputs) con `sink`. No reserva memoria: sirve dentro de un manejador
// de senales o del filtro de excepciones de Windows.
using CrashSink = void (*)(const char* text, std::size_t size, void* ctx);
// Con `frames` (la pila nativa del momento de la falla), tambien las funciones del juego que habia en ella.
void crash_write_report(CrashSink sink, void* ctx, const char* what, void* const* frames = nullptr, int count = 0);

// 0.9.24: quien sabe nombrar las vueltas de la pila que son funciones del juego (kofxi_names, con los nombres del
// SDK de Atomiswave). Lo registra kofxi::guest_frames_init; sin registrar, el informe sale como antes.
using CrashFramesWriter = unsigned (*)(CrashSink sink, void* ctx, void* const* frames, int count, unsigned max_lines);
void crash_set_frames_writer(CrashFramesWriter writer);
// Escribe "guest stack (newest first):" y las funciones del juego de `frames`, si hay quien las nombre.
void crash_write_guest_frames(CrashSink sink, void* ctx, void* const* frames, int count);

// Linux y macOS: instala el manejador de SIGSEGV, SIGBUS, SIGILL, SIGFPE y SIGABRT (escribe logs/crash.txt con la pila,
// avisa en el log y deja que el sistema termine el proceso como siempre). En Windows no hace nada: ahi esta
// kofxi_crash_filter en boot_main, que escribe crash.dmp y llama a crash_write_report.
void crash_install(const char* logs_dir);

// Linux y macOS, modo jugador: copia stdout y stderr a logs/startup.log (el anterior pasa a startup-anterior.log;
// un proceso relanzado por la red sigue en el mismo archivo). Sin terminal, la salida va solo al archivo.
void log_start(bool relaunched);
// Devuelve stdout y stderr a donde estaban y vacia lo pendiente. Antes de relanzar (exec) y al salir.
void log_finish();

// KOFXI_COMPAT_ID (version + huella de las fuentes).
const char* compat_id();

// Fin de logs/startup.log (o del archivo dado): las ultimas `lines` lineas, para COPY REPORT.
std::string log_tail(const std::string& path, unsigned lines);

}  // namespace kofxi
