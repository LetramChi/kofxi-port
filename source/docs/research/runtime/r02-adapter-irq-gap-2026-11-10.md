# R02 — hueco IRQ/FPSCR del adaptador A031/A03A (10-nov-2026)

**Resultado:** el cuerpo C y el forwarder están cubiertos, pero el adaptador de
runtime no. No se implementó en esta pasada; queda el diseño y los bloqueos
exactos para el siguiente agente.

## Hecho verificado

`uni_manual.cpp:1806-1833` sustituye A031/A03A por una lambda que:

- llama `uni_script_a031/a03a(ctx.r[4],ctx.r[5],ctx.r[6], nullptr)`;
- no hace poll de entrada;
- no usa `UniSec4Calls::poll`;
- no captura `pr`, `r15` ni volátiles;
- suma `*_cycles` en bloque.

El original emitido sí tiene poll de entrada y otro antes de llamar al forwarder
(`0x8C096792`), con `__resume` en `0x8C09969A/6C6/6E4/6A2` y `0x8C099A72`.
Por eso un IRQ vencido se entrega tarde y una reanudación no local se pierde.

## Diseño mínimo

`recomp/devices/uni_sec4_abi.h` (cabecera compartida por `uni_manual.cpp` y el
verificador):

1. poll de entrada con `c.pc=Entry`;
2. prólogo exacto: push `pr`, frame `-20` (A031) / `-24` (A03A);
3. si hay forwarder, pre-cobrar 15/21 ciclos y hacer poll en
   `c.pc=0x8C096792` antes del C;
4. `UniSec4Calls` con `poll` que publica, entrega IRQ y vuelve a pull;
5. `ctx.r[0]=Body(...)`; sumar el resto de ciclos;
6. epílogo: `r0=1/2`, pop frame, `pr=read32(sp)`;
7. si `pr != entry_pr`, `c.pc=pr` y `NonLocalReturn`.

Comparar `r0,r15,pr,sr,fpscr,fpul,mach,macl,gbr,vbr,cycles,spc,ssr,sgr` + RAM +
accesos; **no** `memcmp` del `Ctx` completo, porque el original deja volátiles
`r1..r3/t` que el C semántico no reproduce.

## Bloqueos

- El verificador `kofxi_verify_uni_resolvers` no enlaza `uni_manual.cpp`; el
  helper debe vivir en cabecera compartida (`uni_sec4_abi.h`).
- La referencia `dream::devinterp` no hace poll en la entrada de callees; para
  comparar el poll del forwarder hay que registrar una entrada nativa de
  referencia para `0x8C096792`.
- Sin esa referencia, limitar el PASS a IRQ en entrada de A031/A03A y
  documentarlo.
- Ciclos y frame deben coincidir con el emitido o el instante del poll cambia.
- `092C28/086F54` no tienen C; no entran aquí.

## Verificación pendiente

Añadir casos IRQ (`next_event`), `FPSCR!=0`, PR alterado y control sin IRQ en
`verify_uni_resolvers.cpp`; build `build/recomp-r02`; PASS reproducible. No es
aceptación natural ni de partida.
