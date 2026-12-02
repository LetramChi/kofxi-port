// Desglose del tiempo de cada cuadro real (9.9.2): en que se va el tiempo de los cuadros lentos.
// Partes: juego (emular el cuadro, sonido, entradas: lo que queda), rollback (cargas, re-simulacion y
// sus guardados), espera al rival, dibujar, presentar (incluida la espera de vsync) y guardados.
#pragma once
#include <cstdint>

enum KofxiProfPart : int { kProfRender = 0, kProfPresent = 1, kProfHostParts = 2 };

// Suma tiempo a una parte que mide el anfitrion (dibujar, presentar).
void kofxi_prof_add(int part, double us);
// Fin de un cuadro real: trabajo desde que termino la espera anterior hasta antes de esta.
void kofxi_prof_frame(std::uint64_t frame, double work_ms);
// La espera del ritmo que sigue: cuanto se pidio y cuanto duro de verdad.
void kofxi_prof_sleep(double want_ms, double got_ms);
// Resumen final (en el registro de arranque).
void kofxi_prof_report();
