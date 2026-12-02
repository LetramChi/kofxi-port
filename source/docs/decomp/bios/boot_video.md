# Módulo `boot_video` — bios0.ic23 (0x000003D0–0x000004ED)

Dos unidades encadenadas por `bra` (sin `rts`), sin prólogo ni convención de
llamadas estándar. Cuando se llega aquí, ya se decidió no saltarse el logo
(ver `boot_hw.md`, bloque de monedas).

```
boot_video_show_logo (0x03D0)
  -> boot_video_splash_wait (0x0484)
       -> [RAM test OK] boot_cart_check (0x0538, otro lote)
       -> [RAM test falló] halt (ERROR 00, 0x04EA)
```

## Límites en Ghidra

`boot_video_show_logo` no existía como función propia: el rango 0x03D0–0x0425
formaba parte de `FUN_00000350` (ver `boot_hw.md`). Se creó con
`create_function` en `0x000003D0`; el cuerpo resultante (`0x03D0–0x0425`) es
exacto: termina en el delay slot del `bra 0x0484`, justo antes del pool de
literales 0x0428–0x046B, que a su vez termina exactamente donde empieza
`gfx_blit_rom_to_vram` (0x046C) — confirma que no falta ni sobra ningún byte.

`boot_video_splash_wait` (`FUN_00000484`) ya tenía el límite correcto
(`0x0484–0x04ED`, creado en un lote anterior); no requirió cambios de tamaño,
solo rename/firma/comentario.

## 0x000003D0 → `boot_video_show_logo` (antes parte de `FUN_00000350`)

- Firma real: `void boot_video_show_logo(void)`, **noreturn**. Sin parámetros.
- **0x03D0–0x03EA** — setup de framebuffer:
  - `FB_R_SOF1` (0xA05F8050) = 0.
  - `FB_R_SOF2` (0xA05F8054) = 0x500 (offset del campo impar para lectura
    entrelazada; `0x50 << 4` = 0x500, calculado con `shll2`×2 en vez de un
    literal directo).
  - `FB_W_CTRL` (0xA05F8048): `(val & ~8) | 8` — fuerza el bit 3 a 1 (idioma
    estándar de "set bit", no es un no-op real pese a que and y or usan el
    mismo bit aquí).
- **0x03EC–0x03F9** — rellena VRAM: `0xA5000000`, `0x00025800` dwords
  (614 400 bytes = 640×480 px @16bpp, el framebuffer visible completo) con
  el patrón **`0xFFFFFFFF`** (blanco). **Corrección al README**: la entrada
  del flujo de boot decía "limpia VRAM" sin más — no es un clear a negro/cero,
  es un fill a blanco. Corregido abajo.
- **0x03FA–0x0421** — 3 llamadas a `gfx_blit_rom_to_vram` (0x046C, ver
  `gfx.md`) con **stride `r2=0x500` fijo** (640 px @16bpp), cargado una sola
  vez y reusado en las 3 (el puntero a la función también se carga una sola
  vez en `r1` y se reusa, como ya notaba `gfx.md`):

  | # | src ROM (`r3`) | dst VRAM (`r4`) | width_dwords (`r5`) | height (`r6`) | Comparación con README |
  |---|---|---|---|---|---|
  | 1 | `g_boot_logo_img1` = 0x1498 | 0xA503E458 | 0x3C (60) | 0x48 (72) | coincide ("60×72") |
  | 2 | `g_boot_logo_img2` = 0x5818 | 0xA5043548 | 0x58 (88) | 0x30 (48) | coincide ("88×48") |
  | 3 | `g_boot_logo_img3` = 0x9A18 | 0xA5052668 | 0x10 (16) | 0x10 (16) | coincide ("16×16") |

  Para la imagen 3 el compilador reusó el mismo literal (pool 0x468) como
  `width_dwords` y `height` porque ambos valen 16 — confirmado leyendo el
  ASM instrucción a instrucción (`mov.l 0x468,r5` seguido de `mov.l 0x468,r6`),
  no es un error de lectura.
  Posición exacta en pantalla (fila/columna): no derivada con certeza en
  este lote. `gfx_blit_rom_to_vram` suma el stride (`dst_offset`) **antes**
  de la primera fila (ver `gfx.md`), así que la primera dirección escrita es
  `dst_base + 0x500`, no `dst_base`; con eso, imagen 1 cae aproximadamente en
  fila 200, columna ~172 px desde el borde izquierdo — no es una división
  exacta por 640, así que se deja como estimación (confianza media), no como
  hecho confirmado.
- **0x0422** — `bra boot_video_splash_wait` (0x0484).
- Caller: `boot_hw_init` (0x039A, cuando NO hay monedas activas).
- Confianza: **alta** en registros/offsets ROM/tamaños de las 3 imágenes
  (coinciden exactamente con el README, que ya los tenía como hipótesis
  media/baja — ahora confirmados); **media** en la posición VRAM exacta y en
  el color de relleno como "blanco" (0xFFFFFFFF a 16bpp por mitad de word
  suele ser blanco puro, pero no se confirmó el formato de color exacto del
  PVR2 en este modo).

## 0x00000484 → `boot_video_splash_wait` (antes `FUN_00000484`)

- Firma real: `void boot_video_splash_wait(void)`, **noreturn**. Sin
  parámetros.
- **0x0484–0x048A** — `FB_R_CTRL` (0xA05F8044) `|= 5` (display on: bits 0 y
  2, sin decodificar el significado exacto de cada bit).
- **0x048C–0x0494** — espera un flanco de `SPG_STATUS` (0xA05F810C) bit
  `0x2000` (vsync) — sincroniza antes de tocar `VO_CONTROL`.
- **0x0496–0x049E** — `VO_CONTROL` (0xA05F80E8) `&= ~8` (bit 3 = *blank*,
  se pone a 0 → se ve la salida de video).
- **0x04A0–0x04A6** — `gfx_wait_vsync_n(300)` (0x097C, ver `gfx.md`): espera
  300 vsyncs completos (~5 s a 60 Hz) con el logo ya dibujado por
  `boot_video_show_logo` visible en pantalla.
- **0x04A8–0x04B0** — `VO_CONTROL |= 8` (blank = 1, oculta la salida).
- **0x04B2–0x04BE** — rellena VRAM (`0xA5000000`, `0x00025800` dwords, el
  mismo framebuffer completo) con el patrón **`0x528A528A`** (color sólido
  púrpura/gris, no negro). Coincide exactamente con lo que ya anotaba el
  README.
- **0x04C0–0x04C8** — `VO_CONTROL &= ~8` (blank = 0 de nuevo, se ve el color
  sólido).
- **0x04CA–0x04D2** — lee `g_ram_test_error_marker` (0x0CFFFFFC, escrito por
  `boot_memtest_run`, ver `boot_memtest.md`) y compara con `0xFF`.
  - Si **≠ 0xFF** (test de RAM OK o no se corrió) → `bf boot_cart_check`
    (0x0538), continúa el boot normal.
  - Si **== 0xFF** (test de RAM falló):
    `gfx_draw_string` (0x099C, ver `gfx.md`) dos veces:
    1. `str = g_str_error00` (ROM 0x0C34), `dst = 0xA5041200`, `len = 8`
       → `"ERROR 00"`.
    2. `str = g_str_mainmem_error` (ROM 0x0C3C), `dst = 0xA504B168`,
       `len = 17` → `"MAIN MEMORY ERROR"`.
    Luego `bra 0x04EA` (a sí mismo) — **halt** infinito. En C es `hal_sh4_halt()` (HAL de `bra .`; antes era un
    `for (;;) {}` vacío, que en host colgaba el proceso y no se podía testear).
- Caller: `boot_video_show_logo` (0x0422, incondicional al final del logo).
- Confianza: **alta** (todos los literales leídos y contrastados con
  `gfx.md` y con el bloque de strings 0x0BE0–0x0C97 ya documentado en el
  README — los offsets y longitudes de las dos substrings encajan
  exactamente con "ERROR 00" (8) y "MAIN MEMORY ERROR" (17)).

## Cambios aplicados en Ghidra

- `create_function` en `0x000003D0` (separó `boot_video_show_logo` de
  `boot_hw_init`).
- Rename: `FUN_000003d0` → `boot_video_show_logo`,
  `FUN_00000484` → `boot_video_splash_wait`.
- `set_function_prototype` en ambas: `void nombre(void)`.
- `set_function_no_return(true)` en ambas.
- Plate comments con la mecánica completa, registros, tabla de las 3
  imágenes y las 2 strings de error.
- Labels creadas: `g_boot_logo_img1` (0x1498), `g_boot_logo_img2` (0x5818),
  `g_boot_logo_img3` (0x9A18), `g_str_error00` (0x0C34),
  `g_str_mainmem_error` (0x0C3C). `g_ram_test_error_marker` (0x0CFFFFFC) se
  creó junto con `boot_memtest.md` (mismo lote) y se reusa aquí.

## HAL (propuesta, no implementada)

- Ambas unidades reusan primitivas ya propuestas: `hal_pvr_wait_vsync`
  (`gfx.md`), más funciones nuevas candidatas:
  `hal_pvr_set_blank(bool blank)` (encapsula el `and`/`or` de bit 3 de
  `VO_CONTROL`), `hal_pvr_fb_fill32(uint32_t pattern)` (el fill de VRAM,
  reusado 2 veces con distinto patrón: `0xFFFFFFFF` y `0x528A528A`).
- El chequeo de `g_ram_test_error_marker` + las 2 llamadas a
  `gfx_draw_string` + halt es lógica de BIOS, no HAL de hardware.

## Correcciones al README

- **Flujo del boot, 0x03D0–0x0422**: "limpia VRAM" → se aclara que es un
  **fill a blanco** (`0xFFFFFFFF`), no un clear a 0. El fill de 0x0484–0x04EA
  usa `0x528A528A`, ya estaba bien documentado.
- Los tamaños de las 3 imágenes del logo (60×72, 88×48, 16×16, antes con
  confianza **M**) quedan **confirmados** con literales leídos de la ROM →
  confianza **A**. Los offsets ROM (0x1498, 0x5818, 0x9A18) también se
  confirman como los `src` reales usados por `gfx_blit_rom_to_vram`.

## Hipótesis a confirmar en runtime

*(No ejecutado — sin autorización de runtime en este lote.)*

1. Confirmar la posición exacta en pantalla de las 3 imágenes del logo
   (fila/columna) con un volcado de VRAM tras el boot, en vez de derivarla
   solo de la aritmética de direcciones.
2. Confirmar que `0x528A528A` se percibe como el color sólido esperado
   (capturar un frame de flycast durante el boot con el test de RAM forzado
   a OK, en el instante entre el logo y el chequeo de header del cart).
