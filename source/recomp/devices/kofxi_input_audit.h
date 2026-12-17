// 0.9.24 (fase 3 del SDK de Atomiswave): medicion del retraso de los controles dentro del juego.
//
// La biblioteca de la placa (sx_Input, ya decompilada) lee los mandos una vez por cuadro: sxInputExec llama a
// pdExecPeripheralServer de Shinobi y pasa lo leido a sus registros (sxInputPlayer, en 0x8C38C240). El filtro "solo
// lo que siguio apretado en todas las lecturas Maple" (sxInputSample) no se usa en KOF XI: nada lo llama.
//
// Con KOFXI_INPUT_AUDIT=1 (sin red y sin run-ahead) se anota, para cada golpe que se aprieta con el personaje libre:
//   - cuantos cuadros pasan hasta que el registro de la placa (sxInputPlayer[0].press) lo muestra, y
//   - cuantos hasta que el personaje empieza el golpe (la accion cambia a una de ataque).
// Al salir deja logs/input_audit.txt con cada golpe y un resumen. Solo lee la RAM: fuera de KOFXI_SIM_ID.
#pragma once

#include <cstdint>

bool kofxi_input_audit_enabled();
// Una vez por cuadro real, cuando ya se fijaron los botones de P1 para el cuadro siguiente (held: activos en alto,
// botones de Maple). ram apunta a 0x8C000000.
void kofxi_input_audit_frame(const unsigned char* ram, std::uint64_t frame, std::uint16_t held_p1);
// Escribe logs/input_audit.txt (si hubo algo que medir). Tambien al salir.
void kofxi_input_audit_close();
