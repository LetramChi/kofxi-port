# R02 — Retiro del puente al forwarder `0x8C096792` en A031 y A03A

Corte: 2026-10-28. Las hojas Sec4 `0x8C099684` (A031) y `0x8C099A48` (A03A)
dejaban de puente por dirección al forwarder `0x8C096792`
(`uni_sec4_original_call`) porque la versión en C se suponía limitada a los
modos observados en partida. El cuerpo C del forwarder
(`uni_interp_resolve_slot`) es un lift de **las dos** ramas del original y ya se
usaba sin puente desde otras hojas (`uni_script_a029`, `uni_script_a080`) y desde
el propio intérprete Sec4liftado. R02 alinea A031/A03A con esas rutas: ambas
llaman ahora al C directamente.

## Qué se cambió

`decomp/kofxi/src/uni.c` — un único archivo, 13 inserciones / 9 borrados, sin
tocar el orden guest, los ciclos, los polls/IRQ, los accesos a dispositivos ni la
condición de fallo observable:

- `uni_script_a03a` (hoja `0x8C099A48`): `uni_sec4_original_call(calls,
  0x8C096792u, 1u, object, 0u, 0u)` → `uni_interp_resolve_slot(object)`;
  `(void)calls;`.
- `uni_script_a031` (hoja `0x8C099684`): `uni_sec4_original_call(calls,
  0x8C096792u, 1u, object, 0u, 0u)` → `uni_interp_resolve_slot(object)`;
  `(void)calls;`.
- Comentarios de ambas hojas actualizados: el forwarder ya no es «dependencia por
  dirección»; se documenta que la máscara externa de A031 (`0x01E03C00`) es más
  amplia que el test interno del forwarder (`0x01E00000`), de modo que el modo
  `0x00003C00` entra por la rama simple, y que en A03A el forwarder se llama
  siempre (coincide con el desensamblado de `f4-a03a-resolved-table-2026-10-22.md`).

## Por qué es fiel

El lift del forwarder (`uni.c:3549`) reproduce la forma del original
`0x8C096792`:

```c
const uint32_t mode = hal_mem_read32(object + 0xDCu);
if ((mode & 0x01E00000u) != 0u) {
    const uint32_t selector = (uint32_t)(int32_t)(int8_t)hal_mem_read8(object + 0x5F1u);
    const uint32_t argument = hal_mem_read32(object + 0xDCu);
    const uint32_t resolved = uni_8c0d0c60(argument, selector);
    return uni_sdram_read32_or_zero(resolved + 16u);
}
const uint32_t argument = hal_mem_read32(object + 0xDCu);
return uni_8c0a3806(argument);
```

`object+0xDC` se lee dos veces (test y argumento) con la lectura de
`object+0x5F1` en medio, igual que el original; `uni_sdram_read32_or_zero`
preserva el descarte de lecturas fuera de la ventana SDRAM que hace el guest. La
nota `DOMAIN_LIMIT` del verificador no describe una carencia del código: registra
que la captura runtime observó solo los modos `0x100`/`0x205`, que seleccionan la
rama `0x8C0A3806`; la rama `0x8C0D0C60` está ejercitada por fixtures
(`RESOLVER_SLOT_PASS`, mapeado y no mapeado) y por los casos A031/A03A.

## Receta

Binario del verificador: `build/recomp-win-window/kofxi_verify_uni_resolvers.exe`
(construido con `build_verify_resolvers.cmd` → preset `build/recomp-win-window`).
ROM del verificador: `decrypted/ax3201p01.fmem1.dec` (8 MiB), pasada como
argumento porque `KOFXI_VERIFY_ROM` está vacío en el cache.

```text
build\recomp-win-window\kofxi_verify_uni_resolvers.exe decrypted\ax3201p01.fmem1.dec
```

Sin `--unthrottled`, sin perfilador y sin capturas. El fixture de las secciones
A031/A03A fija las dos ramas del forwarder (selector `0`, tabla índice
`0x8C27CC3C` → `0x8C900600`, `*(tabla+0x10)` → `0x8C900100`, y la tabla
`0x8C27CC0C` de `0x8C0A3806`) para que la cadena no caiga en RAM sin inicializar.

## Resultado — el verificador compara el C contra el intérprete

Al retirar el puente, el lado «lifted» de A031/A03A ya no ejecuta el original:
su destino lo produce `uni_interp_resolve_slot`, y el diferencial compara sus
accesos ordenados (ancho y orden) contra el intérprete SH-4 raw del forwarder,
además del retorno, el estado de RAM escrito y el estado del objeto.

```text
A0A3806_CONTEXT_PASS cases=32 sides=4 slots=4 null_and_live=1_each
A0D0C60_CONTEXT_PASS cases=16 sides=4 selector_edges=4 includes_null
RESOLVER_SLOT_PASS branch=0x8C0D0C60 cases=2 mapped_and_unmapped
DOMAIN_LIMIT uni_interp_resolve_slot observed_modes=2 values=0x100,0x205 branch=0x8C0A3806
SEC4_A031_PASS cases=768 operand_values=256 domains=3
SEC4_A03A_PASS cases=54 domains=3 indices=6 values=3
RESULT PASS comparisons=24451104 skipped=1
ABI_STATE_PASS cases=24451104 preserved=SP,PR,GBR,r8-r14,r_bank,FPU_except_FR3_FPUL_for_8c07ff10_path
```

- **A031**: 256 valores del operando × 3 dominios de `+0xDC`
  (`0x01E03C00`, `0x01E00000`, `0x00003C00`) = 768 casos. Los mismos tres
  dominios cubren A03A: 3 dominios × 6 índices × 3 valores = 54 casos.
- El verificador exige igualdad de retorno, accesos externos intercalados, RAM
  escrita y estado del objeto contra el original SH-4; `RESULT PASS` con 24 451 104
  comparaciones y `skipped=1`.

## Alcance del cambio: solo el verificador

El intérprete C de Sec4 (`uni_interpret_sec4`) se alcanza únicamente desde
`recomp/tools/verify_uni_resolvers.cpp` (`uni_interpret_sec4` en `uni.c:3669` →
`uni_sec4_dispatch` en `uni.c:3617`; su único llamador es el verificador). Las
hojas `uni_script_a031`/`uni_script_a03a` solo se invocan desde ese despacho y
desde el propio verificador. Por tanto, el retiro del puente afecta al camino
C/verificado, **no** al arranque: la ROM recompilada que corre el juego no cambia.
`uni_interp_resolve_slot` ya era llamado sin puente por `uni_script_a029`
(`uni.c:2965`) y `uni_script_a080` (`uni.c:1109`), y desde el finalizador del
intérprete (`uni.c:3771`).

## Regresiones

- `ctest -R "^kofxi\.(devices|resume)$"`: **2/2 PASS**.
- `git diff --check`: limpio.
- El cambio es reversible y local: un solo archivo (`decomp/kofxi/src/uni.c`).

## Inventario

Sin cambios de estado por función. `0x8c096792`, `0x8c099684`, `0x8c099a48` y
`0x8c0a3806` siguen con `c_written=True` y `compared`/`integrated`/`accepted` en
`null`; `0x8c0d0c60` sigue ausente del manifiesto. R02 no cierra la puerta de
aceptación, así que no se edita el manifiesto ni el tracker.

## Límites

- R02 **no se cierra**: la evidencia de cierre del lote pide integración runtime
  de A031 y regresión de temporización. Ninguna de las dos existe todavía; el
  diferencial es contra el intérprete, no contra una partida.
- El intérprete C de Sec4 no está conectado al arranque, así que este cambio no
  acredita ejecución de A031/A03A en el juego.
- La rama `0x8C0D0C60` la cubren fixtures, no una captura natural; el dominio
  runtime observado sigue siendo `0x100`/`0x205`.
- Docs previos (`f4-a03a-resolved-table-2026-10-22.md`,
  `f4-sec4-opcode-lift-2026-10-22.md`) describen el puente; quedan desactualizados
  respecto de `uni.c` en ese punto.

## Enlaces

- Cambio: `decomp/kofxi/src/uni.c` (`uni_script_a03a` ~712, `uni_script_a031`
  ~925, forwarder `~3549`).
- Verificador: `recomp/tools/verify_uni_resolvers.cpp` (secciones A031 ~1616 y
  A03A ~1631; forwarder ~1449-1491).
- [Plan maestro, filas Sec4 y R02](../plans/plan-maestro-decomp-port.md).
- [Desensamblado de A03A](../research/runtime/f4-a03a-resolved-table-2026-10-22.md)
  y [lift del opcode Sec4](../research/runtime/f4-sec4-opcode-lift-2026-10-22.md)
  (puente descrito antes de este corte).
