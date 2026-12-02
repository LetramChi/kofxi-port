# R03 — auditoría de overrides C de extras (10-nov-2026)

**Alcance:** qué falta para cablear los slots 8/9/A/B/E/F. **Resultado:** los
cuerpos C y sus contratos existen; faltan cinco adaptadores `call_extra_*`, un
wrapper `_logged` para E y seis registros en `kofxi_configure_manual_functions`.
No hace falta tocar `0x8C12A7E0`, la tabla ni el dispatcher: el override entra
en `call_guest_indirect` por dirección del handler.

## Trabajo mínimo

|Slot|Handler|Cuerpo C|Adaptador|Registro|Contrato|
|---|---|---|---|---|---|
|8|`8C083D80`|`uni_extra_flag8_channel16_regs`|falta `call_extra_flag8_channel16`|falta|TARGET 8 + `--flag8`; poke `0x0080`; lector `8C08E75E`|
|9|`8C083E0E`|`uni_extra_shift_right8_channel16_regs`|falta `call_extra_shift_right8_channel16`|falta|TARGET 9 + `--right8`; lector `8C084142`|
|A|`8C083EA4`|`uni_extra_flag16_pair16_regs`|falta `call_extra_flag16_pair16`|falta|TARGET A + `--flag16pair`; lector `8C084142`|
|B|`8C083F64`|`uni_extra_flag16_triplet16_regs`|falta `call_extra_flag16_triplet16`|falta|TARGET B + `--flag16triple`|
|E|`8C084C86`|`uni_extra_aux_operand_float_regs` + helper `8C095110`|`call_extra_aux_operand_float` ya existe|falta wrapper `_logged`|`--operandfloat`; **sin lector identificado**|
|F|`8C084D02`|cuerpo semántico/register|falta `call_extra_*`|falta|TARGET F; **sin lector identificado**|

Patrón: `call_extra_body<Entry,Body>` ya hace pull del `Ctx`, poll de entrada,
memoria con PC, publish y `nonlocal_return`; los wrappers `_logged` siguen el
modelo de `uni_manual.cpp:277-344` y `:1360-1380`.

## Consumidores

- 8: `0x8C08E75E`; segundo `0x8C090758` sin alcance probado.
- 9/A/B: `0x8C084142` (9 sin flag 16; A/B con flag 16).
- **E/F: sin lector identificado.** F colisiona con words que `0844FC`
  reescribe; E escribe posición `+0/+2` (modo 1) o `+4` (modo 2) sin lector
  float. Cablear el override prueba despacho, no semántica.

## Próximos experimentos

1. Añadir los cinco adaptadores y wrappers; registrar por dirección.
2. `verify_uni_late_extras` TARGET 8/9/A/B/F + IRQ; `verify_uni_extra_e` E.
3. Correr poke `0x0080/0090/00A0/00B0/00E0/00F0` y comprobar que el override
   entra (`kofxi C override entered`), no sólo el handler guest.
4. Para E/F, mantener el límite: no hay observable; no inventar consumidor.

## Límites

- Auditoría estática; no se ejecutó override ni se editó código.
- La semántica de E/F sigue abierta; el despacho forzado no la demuestra.
