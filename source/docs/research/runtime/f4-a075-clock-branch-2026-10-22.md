# F4: la A075, una rama sobre el reloj de ronda (22-oct-2026)

> La primera hoja del censo que **no** es un efecto directo: compara el reloj
> de ronda con una referencia y, solo si se cumple el modo, deja el valor en el
> actor. Verificada contra el SH-4 y contra el guest en el arcade largo, donde
> se ejecuta 515 veces.

## 1. Lo que hace, leído del original

Handler `0x8C09C6B8` ✓ (entrada `0x75` de la tabla de dispatch en RAM
`0x8C12B0B0` ✓). Lee **tres operandos** y termina en el helper `0x8C097D08`
(el mismo de la A01A). Desensamblado entero:

```text
8C09C6B8  sts.l pr,@-r15
8C09C6BA  add   #-20,r15
8C09C6BC  mov.l r4,@(16,r15)     ; operandos
8C09C6BE  mov.l r5,@(12,r15)     ; objeto
8C09C6C0  mov.l r6,@(8,r15)      ; contexto
8C09C6C2  mov   #0,r2
8C09C6C4  mov.w r2,@r15
8C09C6C6  mov.l @(16,r15),r0     ; cursor de operandos
8C09C6C8  add   #2,r0
8C09C6CA  mov.l r0,@(16,r15)
8C09C6CC  add   #-2,r0
8C09C6CE  mov.w @r0,r0
8C09C6D0  mov.w r0,@(6,r15)      ; op0: valor
8C09C6D2  mov.l @(16,r15),r0
8C09C6D4  add   #2,r0
8C09C6D6  mov.l r0,@(16,r15)
8C09C6D8  add   #-2,r0
8C09C6DA  mov.w @r0,r0
8C09C6DC  mov.w r0,@(4,r15)      ; op1: referencia
8C09C6DE  mov.l @(16,r15),r0
8C09C6E0  add   #2,r0
8C09C6E2  mov.l r0,@(16,r15)
8C09C6E4  add   #-2,r0
8C09C6E6  mov.w @r0,r0
8C09C6E8  mov.w r0,@(2,r15)      ; op2: modo
8C09C6EA  mov.w @(2,r15),r0
8C09C6EC  mov   r0,r6
8C09C6EE  extu.w r6,r6           ; r6 = modo (0..65535)
8C09C6F0  mov.w @(4,r15),r0
8C09C6F2  mov   r0,r5
8C09C6F4  extu.w r5,r5           ; r5 = referencia (0..65535)
8C09C6F6  mov.l 0x8C09C720,r4    ; r4 = 0x8C27CB78
8C09C6F8  mov.w @r4,r4           ; r4 = reloj de ronda, SIGN-EXTENDIDO
8C09C6FA  mov.l 0x8C09C724,r3    ; r3 = 0x8C097D7C
8C09C6FC  jsr @r3
8C09C6FE  nop
8C09C700  mov.w r0,@r15
8C09C702  extu.w r0,r0
8C09C704  tst r0,r0
8C09C706  bt 0x8C09C714
8C09C708  mov.w @(6,r15),r0
8C09C70A  mov   r0,r5            ; r5 = op0 (valor)
8C09C70C  mov.l @(12,r15),r4     ; r4 = objeto
8C09C70E  mov.l 0x8C09C728,r3    ; r3 = 0x8C097D08
8C09C710  jsr @r3
8C09C712  nop
8C09C714  mov   #3,r0            ; retorno 3
8C09C716  add   #20,r15
8C09C718  lds.l @r15+,pr
8C09C71A  rts
8C09C71C  nop
```

Los literales `0x8C09C720` y `0x8C09C728` son `78 CB 27 8C` (→ `0x8C27CB78`)
y `08 7D 09 8C` (→ `0x8C097D08`). El helper de comparación `0x8C097D7C`
despacha por el tercer argumento:

```text
modo 0: reloj == referencia       modo 4: reloj >= referencia
modo 1: reloj != referencia       modo 5: reloj <= referencia
modo 2: reloj >  referencia       modo 6: siempre
modo 3: reloj <  referencia       otro:   nunca
```

Las comparaciones `cmp/gt` y `cmp/ge` son **con signo**, y ahí está la
sutileza que costó una pasada: el reloj se carga con `mov.w` (signo-extendido
a 32 bits), mientras que la referencia y el modo pasan por `extu.w`. Para
`reloj = 0xFFFF` el comparador recibe `0xFFFFFFFF`, no `0x0000FFFF`; el modo 0
con referencia `0xFFFF` **no** dispara. La primera versión en C leyó el reloj
como `u16` y el verificador la cazó en el primer caso límite
(`SH4=4 C=5`: el guest no llamaba al helper).

Si la comparación se cumple, `0x8C097D08(objeto, valor)` guarda el valor en
`object+0xF2`, salvo el centinela `0xFFFF`, que levanta el bit 2 de
`object+0x438`. Devuelve 3, así que el intérprete avanza tres operandos.

## 2. El C y los ciclos

`decomp/kofxi/src/uni.c`:

```c
uint32_t uni_script_a075(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint16_t value = hal_mem_read16(operands);
    const uint16_t reference = hal_mem_read16(operands + 2u);
    const uint16_t mode = hal_mem_read16(operands + 4u);
    /* mov.w sign-extiende el reloj; extu.w deja la referencia en 0..65535. */
    const int32_t clock = (int16_t)hal_mem_read16(0x8C27CB78u);
    const int32_t reference_value = (int32_t)reference;
    uint32_t take;
    switch (mode) {
    case 0u: take = clock == reference_value; break;
    case 1u: take = clock != reference_value; break;
    case 2u: take = clock > reference_value; break;
    case 3u: take = clock < reference_value; break;
    case 4u: take = clock >= reference_value; break;
    case 5u: take = clock <= reference_value; break;
    case 6u: take = 1u; break;
    default: take = 0u; break;
    }
    if (mode <= 5u)
        uni_script_a075_cycles = 65u + 2u * mode + (take ? 23u : 0u);
    else if (mode == 6u)
        uni_script_a075_cycles = 96u;
    else
        uni_script_a075_cycles = 73u;
    if (take) (void)uni_8c097d08(object, value);
    return 3u;
}
```

El orden de los accesos es el del original: op0, op1, op2, reloj y, solo
después, la escritura del helper. El override de `recomp/devices/uni_manual.cpp`
cobra `uni_script_a075_cycles`, el coste exacto del camino, medido contra los
bloques generados:

```text
sin llamada al helper: 46 (llamador) + 8 + 2*modo + 11  = 65 + 2*modo
con llamada:           51 (llamador) + 8 + 2*modo + 8 + 21 = 88 + 2*modo
modo 6 (siempre):      51 + 20 + 4 + 21                    = 96
otro modo (nunca):     46 + 21 + 2 + 4                     = 73
```

El helper `0x8C097D08` cuesta 21 por los dos caminos (normal y centinela), así
que el valor `0xFFFF` no cambia el coste. Los 23 de diferencia entre disparar y
no disparar salen del bloque de llamada (6) y del helper (21), menos el salto de
retorno que deja de tomarse (1) y los tres ciclos que el camino de retorno del
comparador ahorra al disparar (3): 6 + 21 − 1 − 3 = 23.

## 3. Verificación contra el SH-4

784 casos: modos 0..7 × siete relojes (`0, 1, 2, 5, 0x7FFF, 0x8000, 0xFFFF`)
× siete referencias × valor normal y centinela. Comparando retorno, accesos,
RAM y estado del objeto:

```text
SEC4_A075_PASS cases=784
PASS: 20950379 comparisons ... against original SH-4.
RESULT PASS comparisons=20950379 skipped=1
```

La suite completa es la que destapó la diferencia de signo: el caso
`reloj=0xFFFF, referencia=0xFFFF, modo=0` hace que el guest **no** dispare y la
primera versión en C sí.

## 4. El diferencial de partida

En la ventana corta del arcade (7300 frames) la hoja no se ejecuta: Whip y
Maxima aún no han entrado. En la sesión larga
`artifacts/arcade-runs/20261010T020041.480546Z` (33.446 frames), mismo binario,
`KOFXI_C_FUNCS=uni_script_a075` contra `none`:

```text
515 ejecuciones de 0x8c09c6b8
SAME=30 DIFF=0   (keyframes 3600..32400, RAM completa de 16 MiB)
```

Los 30 keyframes son idénticos byte a byte. Con eso la hoja entra al
`default_boot` cobrando su coste por camino.

## 5. Lo que queda

- No quedan opcodes del censo: las 21 hojas están levantadas. Quedan los
  diferenciales de partida de A03F y A061.
- La A075 es la primera que depende de estado global (el reloj); las que
  queden pueden necesitar el mismo cuidado con el orden y el signo de las
  lecturas.
