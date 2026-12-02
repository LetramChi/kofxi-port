# R01 — sonda de ejecución natural EC94 / `0C62D6` / `BF808` (12-nov-2026)

**Alcance.** Intentar que los handlers EC94 recuperados y los callees
`0C62D6` / `BF808` se ejecuten de forma **natural** (sin sembrar estado) en una
partida headless, para cerrar la brecha «0 ejecuciones» del informe combinado
del 10-nov. **Resultado:** la sonda **no alcanzó ninguno** de los siete
overrides; todas las entradas quedaron a 0. Es un resultado negativo acotado,
no una prueba de inalcanzabilidad.

## Receta

Escenario nuevo `/tmp/opencode/r01probe/tizoc.toml` (Tizoc P1 vs Kim P2,
1200 frames):

- normales cercanos en los frames 60/100/140/180 (`lp`, `lk`, `hp`, `hk`);
- seis intentos de especial: `qcf+P`, `qcb+P`, `dp+P`, `hcb+K`, `qcf+K`
  (frames 260–646).

Ejecución con los overrides EC94 y los dos callees en opt-in:

```sh
KOFXI_C_FUNCS=uni_a029_0c4d9c_regs,uni_a029_0c4f9c_regs,\
uni_a029_0c5238_regs,uni_a029_0c53e0_regs,\
uni_a029_0c62d6_regs,uni_a029_0bf808_regs \
python3 scripts/run_recomp_versus.py --headless \
  --scenario /tmp/opencode/r01probe/tizoc.toml \
  --binary build/recomp-docker/games/kofxi/kofxi_boot \
  --out /tmp/opencode/r01probe/tizoc
```

## Resultado

Salida del binario al terminar:

```text
kofxi C a029_0c5238: entries=0 returns=0
kofxi C a029_0c53e0: entries=0 returns=0
kofxi C a029_0c4f9c: entries=0 returns=0
kofxi C a029_0c59e0: entries=0 returns=0
kofxi C a029_0c4d9c: entries=0 returns=0
kofxi C a029_0bf808: entries=0 returns=0
kofxi C a029_0c62d6: entries=0 returns=0
```

La corrida sí llegó a la pelea (7135 frames de invitado, `pc 0x8c07dd38`), pero
ninguno de los siete cuerpos se ejecutó.

## Interpretación y límites

- **No prueba inalcanzabilidad.** Que esta lista de entradas no llegue a EC94
  sólo dice que estos normales/especiales de Tizoc, con estas ventanas, no
  despachan el selector `low >= 224`. La tabla EC94 se indexa por
  `actor+0xEA` y por el índice `low-224`; no se atribuyó qué opcode/move
  produce cada índice.
- **Los especiales casi no registraron.** La repetición con
  `KOFXI_VERSUS_SAMPLE_OBJECTS=1` muestra las acciones que Tizoc ejecutó de
  verdad: `88` (close LP), `89/92/95/98` (normales lejanos) y `190` (un
  especial). **Los otros cinco intentos de motion no produjeron acción.** Por
  tanto el negativo es sobre todo del input, no de EC94: sin el especial no
  hay selector que despachar. El control de acciones queda hecho; la sonda no
  prueba nada sobre los índices no ejecutados.
- **Un personaje.** Tizoc cubre los índices 0–7 (`4D9C/4F9C/5238/53E0`). Kula
  (`59E0`) y el resto de caracteres EC94 (`12, 20, 21, 24, 38`) no se
  probaron.
- **Sin cambios de estado.** No se sembró RAM, no se forzó acción y no se
  activaron cheats; si el move no sale con pad normal, esta sonda no lo
  fabrica.
- **No cierra R01.** Sigue faltando la ejecución natural de `0C62D6`/`BF808`,
  la composición de callees y el replay completo con overrides C.

## Siguiente paso concreto

1. Repetir la sonda con `KOFXI_VERSUS_SAMPLE_OBJECTS=1` y confirmar por
   `players[].actionID` qué acciones ejecutó Tizoc; descartar los intentos que
   no registraron.
2. Probar Kula (`0C59E0`) y los caracteres `12/20/21/24/38`.
3. Atribuir el selector `low >= 224` a un move concreto leyendo el dispatch de
   `0C6338` y la cola `0x8C217924` en una captura, en vez de adivinar motions.

## Evidencia

- Escenario: `/tmp/opencode/r01probe/tizoc.toml`.
- Salida: `/tmp/opencode/r01probe/tizoc/stderr.txt`, `report.txt`.
- Contexto: `docs/research/runtime/r01-combined-headless-2026-11-10.md`,
  `docs/research/runtime/r01-ec94-bcde-2026-11-10.md`,
  `docs/research/runtime/r01-dispatch-tables-2026-11-10.md`.
