# F4: transición word de escena 0x8C0950CC

## Código recuperado

`uni_8c0950cc(next_scene)` lee word de **8C27CB64**, escribe ese word en **8C27CB66**, escribe low16 del argumento en **8C27CB64** y pone byte **8C27CAA4** a cero, en ese orden. No cambia el contador 8C27CB90 ni decide ganador, siguiente rival o recursos. El original usa frame privado de cuatro bytes para el argumento y 17 ciclos; esta prueba valida el cuerpo C semántico y accesos externos, no el ABI CPU ni IRQ.

El campo scene de arcade (`recomp/devices/versus.cpp`) lee long en 27CB64, por lo que empaqueta **dos words adyacentes**. El ejemplo 0x03020303 tiene word actual 0303 y word contiguo0302. La rutina0950CC guarda el word anterior en66; otros escritores/submodos requieren investigación, así que no se afirma que todos los valores del word66 sean universalmente una escena anterior.

El indexador de capturas ahora publica `scene_word_27cb64` y `adjacent_word_27cb66` por segmento, conservando el campo raw para reproducción. Los límites antes expresados como 0x03020303→0x03030308 corresponden a actual0303→0308; el significado visual/funcional del0308 sigue sin certificar.

## Comparación diferencial

**524.288 casos**: para cada word0..FFFF se prueban ocho combinaciones, cuatro con word como nuevo argumento (high16=A511) y current en0/0303/8000/FFFF, cuatro con word como current y nuevos valores de ese conjunto. Se varía el flag byte en todos sus256 valores. Coinciden orden de lecturas/stores, words resultantes, borrado del byte y preservación de sus tres bytes vecinos. Los campos anteriores de66 se inicializan BEEF para comprobar que se reemplazan.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec
```

Fuentes originales: `build/recomp/games/kofxi/gen/kofxi_part_08.cpp`, función0950CC, equivalente al SH-4 del payload. Verificador con `call_translated=false`; no callees ni stubs. El cuerpo C está en `decomp/kofxi/src/uni.c`. Evidencia con hashes en `f4-scene-transition-word-2026-10-10.json`.

## Alcance pendiente

Falta observar qué callers realizan estas transiciones durante victoria/progresión y recuperar su política y recursos. No hay activación de este helper C en boot y no se acredita equivalencia completa de escenas, temporizador, IA, partida ni F4.
