# F4: la A03A, la tabla de halfwords del objeto resuelto (22-oct-2026)

> Hermana de la A034/A035, pero el destino no es directamente `object+0x406`:
> antes llama al forwarder `0x8C096792` y escribe en `resolved+0x406`. La
> dependencia por dirección es la misma que la A031 y queda documentada.

## 1. Lo que hace, leído del original

Handler `0x8C099A48` ✓ (entrada `0x3A` de la tabla de dispatch en RAM
`0x8C12B0B0` ✓). Desensamblado entero:

```text
8C099A48  sts.l pr,@-r15
8C099A4A  add   #-20,r15
8C099A4C  mov.l r4,@(16,r15)     ; operandos
8C099A4E  mov.l r5,@(12,r15)     ; objeto
8C099A50  mov.l r6,@(8,r15)      ; contexto
8C099A52  mov.l @(16,r15),r0
8C099A54  add   #2,r0
8C099A56  mov.l r0,@(16,r15)
8C099A58  add   #-2,r0
8C099A5A  mov.w @r0,r0
8C099A5C  mov.w r0,@(2,r15)      ; op0: indice
8C099A5E  mov.l @(16,r15),r3
8C099A60  add   #2,r3
8C099A62  mov.l r3,@(16,r15)
8C099A64  add   #-2,r3
8C099A66  mov.w @r3,r2
8C099A68  mov.w r2,@r15          ; op1: valor
8C099A6A  mov.l @(12,r15),r4     ; r4 = objeto
8C099A6C  mov.l 0x8C099A98,r3    ; r3 = 0x8C096792
8C099A6E  jsr @r3
8C099A70  nop
8C099A72  mov.l r0,@(4,r15)      ; r0 = objeto resuelto
8C099A74  mov.w 0x8C099A94,r3    ; r3 = 0x0406
8C099A76  add   r0,r3            ; r3 = resuelto + 0x406
8C099A78  mov.w @(2,r15),r0
8C099A7A  extu.w r0,r0           ; indice
8C099A7C  shll r0                ; indice * 2
8C099A7E  mov.w @r15,r2          ; op1
8C099A80  mov.w r2,@(r0,r3)      ; u16[resuelto+0x406+indice*2] = op1
8C099A82  mov   #2,r0            ; retorno 2
8C099A84  add   #20,r15
8C099A86  lds.l @r15+,pr
8C099A88  rts
```

Los literales: `0x8C099A94` = `06 04` → `0x0406`, y `0x8C099A98` =
`92 67 09 8C` → `0x8C096792`. El forwarder se llama **siempre**, no solo en
los modos especiales como en la A031. Devuelve un puntero al objeto resuelto
(no un offset), y sobre ese puntero se aplica `+0x406`.

La función gemela inmediata (`0x8C099A9C`) hace lo mismo pero **suma** al
halfword existente; no aparece en el censo de opcodes usados (sería `A03B`).

## 2. El C y la dependencia

`decomp/kofxi/src/uni.c`:

```c
uint32_t uni_script_a03a(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls)
{
    (void)context;
    const uint32_t index = hal_mem_read16(operands);
    const uint16_t value = hal_mem_read16(operands + 2u);
    const uint32_t target = uni_sec4_original_call(calls, 0x8C096792u, 1u,
        object, 0u, 0u);
    hal_mem_write16(target + 0x406u + index * 2u, value);
    return 2u;
}
```

El orden de los accesos es el del original: op0, op1, forwarder y escritura.
El forwarder `0x8C096792` se deja como **dependencia por dirección** por la
misma razón que en la A031: su versión en C (`uni_interp_resolve_slot`) solo
cubre parte de los modos que el original acepta, y el verificador lo reporta
como `DOMAIN_LIMIT`. Levantarlo entero es lo que permitiría quitar también este
puente.

Por eso la A03A **no tiene override** todavía: el juego sigue ejecutando el
handler del guest. El C vive en el intérprete del Sec4 y está verificado; el
diferencial de RAM completa queda a la espera de que el intérprete C se conecte
al boot (F2) o de que se levante el forwarder.

## 3. Verificación contra el SH-4

Tres dominios del forwarder (los mismos de la A031), seis índices pequeños y
tres valores, comparando retorno, accesos, RAM y estado del objeto:

```text
SEC4_A03A_PASS cases=54 domains=3 indices=6 values=3
RESULT PASS comparisons=21278113 skipped=1
```

El fixture es el de la A031: `0x8C9005F1` a 0, la tabla de `0x8C27CC3C`,
`0x8C900610` → `0x8C900100`, `0x8C27CC0C` y `0x8C900630` → `0x8C900100`, de
modo que el forwarder devuelve `0x8C900100` y la escritura cae en la ventana
comparada (`0x8C900506 + índice*2`).

## 4. Lo que queda

- No quedan opcodes del censo: las 21 hojas están levantadas. Quedan los
  diferenciales de partida de A03F y A061.
- Levantar `0x8C096792` entero para poder quitar el puente de la A031 y de la
  A03A y darles diferencial de juego.
