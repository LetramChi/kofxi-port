# Calculador superior de efecto de daño: recuperación y comparación

La función `0x8C0A5378` tiene una implementación C seleccionable como
`uni_combat_compute_damage_effect`. Su ABI tiene cuatro argumentos en registros
y cuatro en la pila. El recorrido observado es:

1. `0x8C0A500C` obtiene el parámetro firmado usando selector, flags, índice de
   registro y categoría. Si el resultado es cero, retorna cero sin consumir RNG.
2. `0x8C0BCF8C(selector, flags, 0)` extrae un byte del primer word del registro
   runtime, con el lane elegido por `selector & 0x0100`.
3. `libc_rand` avanza el estado en `0x8C1327EC`; el retorno multiplicado por
   `0.0002746582` pasa por `FTRC` y luego se le resta cuatro.
4. Suma ese término al byte, lo convierte a float y divide entre `100.0`.
   Multiplica en orden por `0x8C0A522C` y `0x8C0A52CA`.
5. Multiplica por el parámetro firmado, trunca con `FTRC`, conserva el halfword,
   limita el valor a un mínimo de uno y lo niega. El bit `0x00100000` del cuarto
   argumento fuerza el retorno `-1`.

El verificador aislado ejecuta el calculador SH-4 desde el frame llamador
guardado en la captura de entrada de `0x8C0A52CA`. Reconstruye la pila y los
registros de `0x8C0A5378`, revierte un paso del LCG para restaurar el RNG de
entrada y compara retorno y RAM externa contra C. La matriz ampliada pasa 458
casos: las 19 combinaciones de flags (`0x1`, `0x4`, `0x800`, `0x04000000` y
flags irrelevantes de control) × seis categorías (`0, 1, 2, 3, 4, 255`) ×
cuatro estados RNG (`0`, `1`, `0x12345678`, `0xffffffff`), más el lane alterno
del byte y la condición que fuerza `-1`. Esto cruza las composiciones y
truncamientos secuenciales del parámetro con categorías y estados RNG en una
captura viva; no sustituye otras tablas o valores de personaje.

```sh
build/recomp/kofxi_verify_uni_combat_damage_effect \
  artifacts/uni-decomp/ash-versus/f3-damage-bucket-candidate-2026-10-09b/uni-probe/damage-bucket-entry.ram \
  artifacts/uni-decomp/ash-versus/f3-damage-bucket-candidate-2026-10-09b/uni-probe/damage-bucket-entry.json
```

La función también se activó durante un combate reproducible. El comparador
registra 120 muestras coincidentes, RAM de ambos luchadores idéntica en 0x600
bytes y los mismos cambios de vida 112→109 y stun 112→107→108→109. Base y
candidata usaron el mismo binario, flash inicial, equipos e inputs. El reporte
integrado está en
[`ash-88-damage-compute-manual-c-2026-10-09.json`](ash-88-damage-compute-manual-c-2026-10-09.json).

La matriz aislada parte de un único estado real: faltan otras combinaciones de
flags de escala, valores límite de tabla y datos de otros receptores/personajes.
El combate no captura eventos instrumentados de contacto o contadores. El
calculador C llama directamente a los tres subhelpers C, así que el log registra
la entrada al calculador y no entradas de override separadas para cada helper.
F3 mantiene abiertas la generalización de condiciones y la ruta completa
input → acción → efectos; esta evidencia respalda el golpe y estado capturados.
