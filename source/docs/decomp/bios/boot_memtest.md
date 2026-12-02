# Módulo `boot_memtest` — bios0.ic23 (0x000002C0–0x0000030F)

Una sola unidad, sin `rts` (termina en `bra`), encadenada desde
`boot_regtable_init` (0x0204) y hacia `boot_hw_init` (0x0350). Sin prólogo ni
convención de llamadas estándar.

## 0x000002C0 → `boot_memtest_run` (antes `FUN_000002c0`)

- Firma real: `void boot_memtest_run(void)`, **noreturn**. Sin parámetros:
  todo el estado (semilla, destino, contador) viene de literales en el pool
  0x2EC–0x2F8 y 0x310–0x317.
- Test de la SDRAM completa con un LFSR de 32 bits (`gfx_lfsr_next`, 0x0318,
  ver `gfx.md`), llamado por `jsr @r11`:

  | Literal | Dirección pool | Valor |
  |---|---|---|
  | semilla | 0x2EC | `0x80000000` |
  | destino | 0x2F0 | `0xAC000000` (SDRAM, alias P2 sin caché) |
  | contador | 0x2F4 | `0x00400000` (words) |
  | `gfx_lfsr_next` | 0x2F8 | `0x00000318` |
  | valor de error | 0x310 | `0xFF` |
  | dirección del marcador | 0x314 | `0x0CFFFFFC` |

  **Corrección al inventario de hardware del README**: la tabla listaba el
  rango de test como `0xAC000000–0xAC3FFFFF` (4 MiB). El contador real
  (`0x00400000` **words**, no bytes) cubre `0xAC000000–0xACFFFFFF`
  (4 194 304 × 4 bytes = 16 MiB). Corregido en el README (ver abajo).

- **Secuencia** (dos pasadas sobre el mismo rango, orden estrictamente
  ascendente, sin reinicio de dirección entre ellas salvo al re-arrancar la
  pasada 2):
  1. **Escritura** (0x2C0–0x2D3): `r0 = semilla`; por cada word desde
     `0xAC000000` en adelante: `r0 = gfx_lfsr_next(r0)`; `*r1++ = r0`;
     `contador--`; repite `0x400000` veces.
  2. **Verificación** (0x2D4–0x305): reinicia `r0 = semilla`, `r1 = 0xAC000000`,
     `r2 = 0x400000`; por cada word: `r0 = gfx_lfsr_next(r0)`; compara
     `*r1++` con `r0`. Si coinciden todas → `bra 0x0350` (éxito). Si alguna
     difiere → salta a 0x306 sin seguir verificando el resto.
  3. **Registro de fallo** (0x306, solo si la verificación falló):
     `*g_ram_test_error_marker (0x0CFFFFFC) = 0xFF`, y cae también en
     `bra 0x0350`.
- **Conclusión clave**: la función **siempre** termina saltando a
  `boot_hw_init` (0x0350), pase o falle el test — el fallo solo se registra
  en el marcador de 0x0CFFFFFC, que `boot_video_splash_wait` (0x04CA, otro
  módulo) lee más adelante para decidir si mostrar "ERROR 00 / MAIN MEMORY
  ERROR" y colgar. No hay salto directo a la rutina de error desde aquí.
- Caller: `boot_regtable_init` (0x0294–0x02A0), solo si `AW_COIN_INPUT`
  (0xA0600280) bits 1:0 indican que no hay monedas activas (ver
  `boot_init.md`, ya documentado con confianza alta).
- Confianza: **alta** (todos los literales leídos byte a byte de la ROM,
  algoritmo LFSR ya verificado en `gfx.md`).

## Cambios aplicados en Ghidra

- Rename: `FUN_000002c0` → `boot_memtest_run`.
- `set_function_prototype`: `void boot_memtest_run(void)`.
- `set_function_no_return(true)`.
- Plate comment con la tabla de literales, las 3 fases y la corrección de
  rango de RAM.
- Label `g_ram_test_error_marker` creada en `0x0CFFFFFC` (RAM, bloque
  0x0C000000 ya existente en el proyecto Ghidra) — reusada también por
  `boot_video_splash_wait` (módulo `boot_video`, mismo lote).
- Límite de función: ya existía correcto (`0x2C0–0x30F`, creado en un lote
  anterior como split point); no requirió cambios de tamaño en este lote.

## HAL (propuesta, no implementada)

- No toca hardware directamente más que RAM (`0xAC000000`, alias físico de
  la SDRAM) y el marcador `0x0CFFFFFC` — ambos son memoria, no MMIO, así que
  no necesitan `hal_regs.h`. Candidato a implementarse como
  `bios_ram_test_run(void)` en la capa de "BIOS logic" (no HAL de hardware).

## Hipótesis a confirmar en runtime

*(No ejecutado — sin autorización de runtime en este lote.)*

1. Confirmar que flycast realmente ejecuta las 4M iteraciones sin acelerar
   el timing de forma que cambie el comportamiento observable (no debería
   afectar la lógica, solo la duración del boot).
2. Verificar en runtime que `0x0CFFFFFC` cae dentro de RAM emulada y no en
   un alias que flycast trate de forma especial (no debería, es RAM lisa,
   pero no confirmado dinámicamente).
