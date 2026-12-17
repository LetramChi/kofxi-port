// 0.9.24: nombres de las rutinas del juego tomados del SDK de Atomiswave (aw-sdk), para el informe de cierre y los
// logs. La tabla sale de scripts/import_sdk_symbols.py (kofxi_sdk_names.inc): modulos de Sega, CRI e Hitachi
// ubicados en el programa, sus rutinas y datos, y los modulos sx_ de la placa que ya coinciden.
//
// Ademas pasa de una direccion del codigo nativo (una vuelta de la pila) a la funcion del juego que la contiene,
// en los tres sistemas y sin archivo .map: cada funcion traducida es una funcion C++ propia, y la tabla de
// funciones del runtime dice a que direccion del juego corresponde cada una.
//
// Solo para mostrar: esta fuera de KOFXI_SIM_ID y no cambia la simulacion ni las repeticiones.
#pragma once

#include <cstddef>
#include <cstdint>

#include "kofxi_crash.h"

namespace kofxi {

// Nombre del SDK para una direccion del juego. `symbol` puede ser nullptr (la direccion cae en un modulo conocido
// pero no en una rutina con nombre); `module` y `library` tambien, si la direccion no esta en ningun modulo.
struct GuestName {
    const char* symbol = nullptr;
    std::uint32_t offset = 0;  // bytes desde el inicio de `symbol`
    const char* module = nullptr;
    const char* library = nullptr;
    bool code = false;
};
bool guest_name(std::uint32_t guest_addr, GuestName& out);

// Arma la tabla de direcciones nativas de las funciones traducidas (una vez, al arrancar: reserva memoria).
// Despues, guest_from_host no reserva nada y sirve dentro de un manejador de senales.
// `fences`: funciones nativas de otras partes del programa (las de boot_main, por ejemplo). Despues de la ultima
// funcion traducida no se sabe donde termina; la primera de estas que quede por encima marca el limite.
void guest_frames_init(const void* const* fences = nullptr, std::size_t fence_count = 0);
// Direccion del juego de la funcion traducida que contiene `pc` (una vuelta de la pila), o 0 si no es codigo
// traducido o la tabla no esta armada.
std::uint32_t guest_from_host(const void* pc);

// Escribe las vueltas de la pila que son funciones del juego, con el nombre del SDK cuando lo hay:
//   "  fn_8c0f4b24  sxCoinInit  [sx_Coin, sx (board library)]"
// Sin reservar memoria. Devuelve cuantas escribio.
unsigned write_guest_frames(CrashSink sink, void* ctx, void* const* frames, int count, unsigned max_lines = 16);

// La misma linea para una sola direccion del juego (sin "  " delante ni salto de linea al final), en `buf`.
void format_guest_name(std::uint32_t guest_addr, char* buf, std::size_t size);

// "aw-sdk AAAA-MM-DD, N names": de que SDK salio la tabla.
const char* sdk_names_info();
// Cuantas funciones traducidas tiene la tabla de direcciones nativas (0 si no esta armada).
std::size_t guest_frames_count();

}  // namespace kofxi
