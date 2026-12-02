# F4: A034 y A035, la tabla de halfwords de `object+0x406` (22-oct-2026)

> Dos hojas gemelas del mismo bytecode: la primera **escribe** una entrada de
> una tabla de halfwords, la segunda **suma** a esa entrada. Comparten el
> índice (el primer operando), la base `object+0x406` y el retorno 2.

## 1. Lo que hacen, leído del original

### A034 — `0x8C099846`

```text
r0 = u16[operandos]        ; indice
r2 = u16[operandos+2]      ; valor
r3 = objeto + 0x406
u16[r3 + indice*2] = r2
return 2
```

### A035 — `0x8C099886`

El mismo esqueleto, pero la última operación es una suma:

```text
r1 = u16[r3 + indice*2]
r1 = r1 + u16[operandos+2]
u16[r3 + indice*2] = r1
return 2
```

El literal de la base está en `0x8C09987E` (A034) y en `0x8C0998C2` (A035):
los dos son `06 04` → **`0x0406`**. El índice se extiende con `extu.w` y se
multiplica por 2 con `shll`; la suma de direcciones es de 32 bits (el HAL
enmascara como el bus). El valor que se escribe es el halfword bajo del
segundo operando: en A035 el `add` es de 32 bits sobre el valor
signo-extendido, pero sólo se guarda el halfword, así que el resultado del C
coincide módulo 2^16.

## 2. El C

`decomp/kofxi/src/uni.c`: `uni_script_a034` y `uni_script_a035`, declaradas
en `uni.h` y conectadas por dirección en `uni_sec4_dispatch`.

**El orden de accesos importa** y el verificador lo comprueba: el original
lee primero el índice, después el valor y sólo entonces toca la tabla. En
A035 la primera versión del C leía la tabla antes del valor (el orden de
evaluación de argumentos de C no está definido); el verificador lo detectó
como `interleaved memory access mismatch` y se corrigió leyendo el valor en
una frase aparte.

## 3. Verificación contra el SH-4

Todos los índices (65536) y tres valores del segundo operando para la
escritura; para la suma, además, dos valores iniciales de la entrada:

```text
SEC4_A034_PASS cases=196608
SEC4_A035_PASS cases=393216
ABI_STATE_PASS cases=20949595 preserved=SP,PR,GBR,r8-r14,r_bank,...
PASS: 20949595 comparisons ... against original SH-4.
RESULT PASS comparisons=20949595 skipped=1
```

## 4. El diferencial de partida

### A034: versus, porque el arcade no la alcanza

La sesión de arcade sólo pone tres personajes (ids 0, 1 y 2) y ninguno de los
que usan A034 (Benimaru 203/204, Duck King 256..263, B. Jenet 262, Whip
256..261, Kensou 204, K' 212/217). En 7300 frames de arcade la hoja no se
ejecutó ni una vez.

Para provocarla se añadió un escenario de versus,
`recomp/scenarios/a034-duck-king-win.toml`: Duck King gana el punto con la
salud del P2 forzada a 0 en el frame 120 y ejecuta sus acciones de victoria
(las 256..263). El override se ejecutó **70 veces** y las seis capturas de RAM
completa (frames 100, 150, 200, 300, 500 y 800) son idénticas byte a byte
contra el guest puro:

```text
capture-100-before.ram  SAME      capture-300-win-c.ram  SAME
capture-150-win-a.ram   SAME      capture-500-settle.ram SAME
capture-200-win-b.ram   SAME      capture-800-end.ram    SAME
```

### A035

En el arcade reproducido, `KOFXI_C_FUNCS=uni_script_a035` contra `none`
durante 7300 frames: **51 ejecuciones** y los cinco keyframes (3600, 5870,
6238, 6786 y 7200) idénticos byte a byte. Sus acciones son de Whip
(212/213/215/216/224/225), que aparece en la sesión y las ejecuta dentro de
esa ventana.

Las dos hojas quedan en el `default_boot`, cobrando los ciclos del original
(28 y 30).

## 5. Lo que queda

- No quedan opcodes del censo: las 21 hojas están levantadas. Quedan los
  diferenciales de partida de A03F y A061.
