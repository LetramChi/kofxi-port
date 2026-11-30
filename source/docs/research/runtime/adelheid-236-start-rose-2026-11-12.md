# Adelheid — 236+Start (acción 206) y la llamada a Rose (12-nov-2026)

**Alcance.** Estudio del taunt especial de Adelheid `236+Start`, que en el
juego llama a su hermana Rose. **Resultado principal:** el input ejecuta la
**acción 206**; su script reproduce una animación de estado y crea **dos
objetos** (acciones 18 y 21) con los sprites de Rose, que cruzan la pantalla
sin cajas activas. El sprite de Rose vive **en el propio `.UNI` de Adelheid**
(no en los bancos 0028/0030/0031).

## 1. Identidad

| Dato | Valor |
|---|---|
| Personaje | Adelheid (`char 0x23`, UNI `0074_0023.UNI`, PAL `0073_0023.PAL`) |
| Input | `236+Start` (down, down-right, right+Start) |
| Ventana | **pasos de 2 frames**; con 1/3/4/5 frames sale el taunt 270 |
| Acción | **206** |
| Escenario | `/tmp/opencode/action-select/adel-g2.toml` |
| Captura | `/tmp/opencode/action-select/adel-g2/events.ndjson` (con `KOFXI_VERSUS_SAMPLE_OBJECTS=1`) |

La tabla de comandos de Adelheid da `206: f1=38` (→ CIB[3], el patrón QCF) y
`f5=0x2020` (botón Start). Por eso el mismo `CIB[3]` con otro `f5` produce
otro especial.

## 2. Ventana de input

Con el mismo escenario, variando el paso del QCF:

| Paso | Acción |
|---:|---:|
| 2 | **206** |
| 3 | 270 (taunt) |
| 4 | 270 (taunt) |
| 5 | 270 (taunt) |

El QCF tiene que completarse rápido; si se espacia, el taunt universal 270
gana antes de que el candidato de comandos vea el motion.

## 3. El script de la acción 206

Sec5 `+0x34E` → entry 131 → Sec4 `+0xE90..0xEC8`:

```text
A001 00AF              ; animación 175 (1 frame, TD 0, cajas 0xC)
A010
A029
A01B FFFF 0004         ; efecto de pantalla (no sonido)
A028
A029
A003 0012 0000 0002 FFC0 0000 0001   ; crea objeto con acción 0x12 = 18
A003 0015 0000 0002 FFC0 0000 0001   ; crea objeto con acción 0x15 = 21
A01A 0000 0001         ; escribe siguiente estado si pasa la puerta
A028
A05C
```

`A003` es el opcode de **creación** (`uni_script_a003` →
`uni_8c096ab0`): el primer operando se escribe en `actor+0xF0`, o sea, es el
**actionID del objeto creado**. Los demás operandos son posición
(`FFC0` = −64), orientación (tipo 2) y un byte de estado.

## 4. Runtime: los dos objetos

A partir del frame 50 aparecen dos objetos nuevos en la tabla de actores:

| Frame | Objeto | Char | Action | Descriptor | X | Y | Cajas |
|---:|---:|---:|---:|---|---:|---:|---:|
| 50 | idx 6 | 35 (Adelheid) | **18** | `0x400` | 292 | 672 | 0 |
| 50 | idx 7 | 35 (Adelheid) | **21** | `0x400` | 292 | 672 | 0 |
| 70 | idx 6 | 35 | 18 | `0x400` | 367 | 672 | 0 |
| 70 | idx 7 | 35 | 21 | `0x400` | 367 | 672 | 0 |

Los dos avanzan a ~4 px/frame, sin cajas activas, y usan el contexto de
Adelheid (`char 35`) y el descriptor `0x400`. Los `anim_ptr` son
`0x8CE23EA8` (acción 18) y `0x8CE23EAB` (acción 21), dentro del Sec4 de
Adelheid.

## 5. Las animaciones de Rose

La cadena de los objetos creados:

| Acción | Sec5 entry | Sec4 anims | Sec10 | TDs |
|---:|---:|---|---|---|
| 18 | 14 | 15, 16 | `+0x157C` (6 frames), `+0x1610` (5) | 22, 23, 24, 28, 29, 19 |
| 21 | 11 | 7, 8 | `+0x1290` (6), `+0x1324` (5) | 22, 23, 24, 28, 29, 19 |

Los TDs son de 8×18, 10×18, 12×16, 10×20 y 8×18 unidades (64×144 a 96×128
px). Renderizados con `0073_0023.PAL` (paleta 0) dan una **chica rubia con
vestido verde**: Rose. El sprite está en el **Sec11/Sec22 de Adelheid**, no
en los bancos de efectos `0028/0030/0031`.

Los dos objetos comparten TDs pero van en fases distintas del ciclo
(`frame_word` 381 vs 321 en el frame 50). Eso produce una imagen doble o dos
copias de Rose avanzando juntas; el motivo exacto de las dos creaciones (dos
copias, capas o dos hermanas) no está cerrado.

## 6. Qué cambia

- **236+Start está identificado y reproducido**: acción 206, con ventana de
  QCF de 2 frames.
- **El taunt crea dos objetos con las acciones 18/21**, no un efecto de los
  bancos 0030/0031; Rose vive en el UNI de Adelheid.
- **Los sprites de Rose están localizados**: acciones 18/21 → anims 15/16 y
  7/8 → TDs 22/23/24/28/29/19 → Sec22.
- **El botón Start** ya no es una excepción: `f5=0x20` es una máscara más y
  `CIB[3]` el patrón QCF.

## 7. Límites

- **No se observó reproducción de audio** en la creación; los ADX/OSB siguen
  sin puente validado.
- **La duplicación de Rose** (dos objetos) no está explicada; podrían ser dos
  capas o dos copias con fase distinta.
- **La paleta** es la de Adelheid (`0073_0023.PAL`); no se comprobó si el
  juego usa una ranura distinta para Rose.
- **Sin Mac/Flycast**: sólo headless, seed 1.
- **No cierra R01.**

## 8. Evidencia

- Escenario: `/tmp/opencode/action-select/adel-g2.toml`.
- Runtime: `/tmp/opencode/action-select/adel-g{2,3,4,5}/events.ndjson`.
- Sprites: `/tmp/opencode/rose/td{016,017,018,019,020,022,023,024,028}.png`.
- Script: `decomp/kofxi/src/uni.c` (`uni_script_a003`, `uni_8c096ab0`,
  `uni_creation_body`); `scripts/trace_uni_action.py` para la cadena.
- Tablas: `command-tables-static.json` (Adelheid 206, `f1=38`, `f5=0x2020`).
