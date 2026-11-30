# Prompt del orquestador — decompilación de KOF XI

Trabaja desde la raíz de `kofxi_aw_modding` y continúa la decompilación
funcional a C99 de `decrypted/ax3201p01.fmem1.dec`.

## Reglas

- Lee primero `decomp/CONVENTIONS.md`, `docs/decomp/kofxi/README.md`,
  `docs/decomp/kofxi/startup.md` y `docs/decomp/kofxi/progress.md`.
- Usa subagentes con encargos concretos: explorador/analista, lifter y reviewer.
  Cada lote cubre como máximo ocho funciones y cada worker posee archivos
  distintos. Solo un agente puede escribir en Ghidra y solo uno puede usar
  Flycast-GDB.
- El archivo completo se importa en `0x8C00FF00`; un payload extraído desde
  offset `0x100` se importa en `0x8C010000`. No vuelvas a usar `0x8C000000`
  como base del archivo.
- Mantén una función C por función original. Conserva anchos, signo, overflow,
  orden de accesos y delay-slot observable. Los MMIO y registros SH-4 pasan por
  HAL.
- No inventes nombres. Si propósito o firma no están sustentados, conserva
  `FUN_8c...` y anota la duda.
- Tras cada lote: verifier contra asm, tests significativos, export de
  anotaciones, tracker y commit en español. Un `NEEDS CHANGES` vuelve al lifter
  como máximo dos veces.

## Preparación

1. Verifica que existan los 3498 exports en
   `decomp/_ghidra_export/kofxi/`; si Ghidra cambió, regenera con
   `scripts/ghidra/export_decomp.py kofxi`.
2. En Ghidra crea los límites ausentes de startup indicados en `startup.md`,
   marca pools/strings como data y exporta anotaciones. La primera función
   exportada hoy es `0x8C0102A0`, por lo que no se puede asumir que el entry ya
   esté cubierto.
3. Crea build host para `decomp/kofxi/` y una HAL de memoria/CPU mínima. No
   reutilices punteros host para direcciones guest de 32 bits.

## Orden de módulos

1. `startup`: entry, CCR/SR/VBR/FPSCR, secciones y arrays init/fini.
2. `libc`: hojas de `0x8C0FC000–0x8C0FD000`, empezando por `memset`.
3. `cart_io`: dispatcher y loaders `0x8C03E410–0x8C03FA40`.
4. `pvr_resource`: parsers/transformaciones y commits a VRAM ya documentados.
5. `sx_core`: interrupciones, input, coin, SRAM/backup, output y test.
6. `menus`: sistema común, Game Settings y Time Release.
7. lógica del juego, de hojas hacia coordinadores.

Para cada módulo: analista → lifter → reviewer → tests → anotaciones → tracker
→ commit. Usa runtime solo para calls indirectas o estados no resolubles de
forma estática.

## Primer lote concreto

- `0x8C0100E4`, `0x8C0100F0`, `0x8C0102A0`, `0x8C010344`,
  `0x8C010374`, `0x8C0103A8`, `0x8C0103D8`.
- El siguiente lote cubre `0x8C010000`, `0x8C010200`, `0x8C010268` y
  `0x8C0102FA`, porque requieren HAL o ABI no estándar.
- En paralelo se puede analizar el vecindario de `0x8C0FC8A0` para formar el
  primer lote `libc`.
