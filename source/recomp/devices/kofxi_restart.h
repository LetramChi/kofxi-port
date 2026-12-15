// Reinicio del programa completo ("reset del ROM"): el recomp vuelve a arrancar desde cero sin que el
// usuario cierre y abra la aplicación. Se relanza el mismo ejecutable con los mismos argumentos; la flash
// y los ajustes persistentes se conservan, como en un apagado y encendido de la máquina.
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace kofxi {

// Guarda la línea de comandos del arranque (main). Los punteros solo se leen durante la llamada.
void remember_command_line(int argc, char** argv);

// Línea de comandos recordada, ya lista para relanzar.
const std::vector<std::string>& restart_command();

// Función que se ejecuta justo antes de relanzar (guardar la flash, por ejemplo).
void set_before_restart(std::function<void()> hook);

// Relanza el programa. En POSIX reemplaza el proceso (exec); en Windows crea el proceso nuevo y termina
// el actual. Solo vuelve (con false) si no se pudo relanzar o si ya se relanzó demasiadas veces seguidas
// (KOFXI_RESTART_COUNT, tope 10: evita un bucle si el juego pide el reinicio en cada arranque).
bool restart_process();

// Reinicio del juego dentro del mismo proceso y de la misma ventana: se lanza RestartRequested (que el
// arranque captura al salir de la sesion de emulacion) y el bucle de main crea un sistema nuevo desde cero.
// Con KOFXI_RESTART_EXEC definida se usa restart_process() en su lugar (relanzar el proceso entero).
// Devuelve false (sin lanzar nada) si se pidieron 10 reinicios seguidos con sesiones de menos de 600 frames.
struct RestartRequested {};
bool restart_game(unsigned long long session_frames);
// true una vez tras un RestartRequested; el bucle de main lo consulta para empezar otra sesion.
bool take_restart_request();

// 0.9.15 (Windows): si este programa es la copia vieja kofxi_boot.exe y al lado esta KOFXI.exe, abre KOFXI.exe
// con los mismos argumentos y termina este proceso (no vuelve). Asi quien abre kofxi_boot.exe (un acceso directo,
// o el relanzado de una actualizacion hecha desde la 0.9.14) termina en KOFXI.exe, que guarda la copia en backup.
// En otro caso no hace nada.
void hand_over_to_kofxi_exe();

// Cita un argumento para la línea de comandos de Windows (comillas si lleva espacios o comillas).
std::string quote_windows_arg(const std::string& arg);

}  // namespace kofxi
