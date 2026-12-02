# UNI — funciones semánticas recuperadas

Actualizado: 2026-10-08. C99: `decomp/kofxi/src/uni.c`; interfaz: `include/uni.h`.

## Funciones recuperadas

| SH-4 | C | Comportamiento |
|---|---|---|
| `0x8C0BC8E8` | `uni_select_script_section` | Remapea los 16 bits bajos del selector por `0x8C35B058`; lee un campo de descriptor con stride `0x98` |
| `0x8C096016` | `uni_resolve_script_entry` | Resuelve una entrada de la tabla de scripts usando offsets relativos al inicio del payload |
| `0x8C0825E4` | `uni_request_animation` | Guarda un ID de animación y marca una solicitud diferida en el estado de animación |
| `0x8C097E5A` | `uni_script_a001` | Procesa el operando de A001 cuando el gate del objeto lo permite |
| `0x8C098A54` | `uni_script_a01b` | Gate por máscara en `object+0x281`; escribe `+0xF2` o activa el sentinel en `+0x438` |
| `0x8C098AAE` | `uni_script_a01c` | Guarda dos words y el resultado de `FTRC(u16 * float(object+0x94))`; activa `+0x46C` |
| `0x8C098E20` | `uni_script_a024` | Compara un umbral u16 con `object+0x400` y llama a la hoja compartida |
| `0x8C099450` | `uni_script_a02c` | Compara `object+0x1C` signed con el segundo operando desplazado 16 bits |
| `0x8C09BE06` | `uni_script_a06a` | Gate por lado usando `object+0xDC` y la tabla `0x8C27CBB6`; comparte la hoja de A01B |
| `0x8C09BE64` | `uni_script_a06b` | Activa bit 1 del word de gate del lado calculado desde `object+0xDC` |
| `0x8C09CC98` | `uni_script_a080` | Resuelve el contexto Sec4 y aplica un valor cuando coinciden gate y selector |
| `0x8C0991BE` | `uni_script_a029` | Cuerpo C parcial; ocho callees conservan bridge explícito SH-4 |
| `0x8C095FD6` | `uni_restart_saved_script` | Restaura el cursor guardado, actualiza flags y limpia +404 |
| `0x8C099166` | `uni_script_a028` | Guarda el cursor de operandos y decide reinicio o limpieza del gate |

El C fue revisado contra el desensamblado y los pools del archivo original.
Los exports existentes de Ghidra apoyan las tres primeras funciones; la cuarta
se recuperó del ASM completo y de la traza nativa. No se modificó Ghidra.

## Selección de sección y resolución de entrada

Pools de `0x8C0BC8E8`, leídos del binario con base de archivo `0x8C00FF00`:

| Pool | Valor | Uso |
|---|---|---|
| `0x8C0BC950` | `0x0098` | Stride del descriptor |
| `0x8C0BC954` | `0x8C35B058` | Tabla de remapeo de clase |
| `0x8C0BC958` / `0x8C0BC95C` | `0x00008300` / `0x8C35B200` | Primera rama: Sec4 |
| `0x8C0BC960` / `0x8C0BC964` | `0x00600C00` / `0x8C35B208` | Segunda rama: Sec6 |
| `0x8C0BC968` / `0x8C0BC96C` | `0x01803000` / `0x8C35B210` | Tercera rama: Sec8 |

Las ramas tienen prioridad: la primera máscara coincidente gana. Si ninguna
coincide, el original devuelve el byte remapeado con extensión de signo.
Ese camino no devuelve necesariamente cero ni un puntero válido.

`0x8C096016` llama al selector y luego lee, en este orden:

```text
count  = u16(section)
offset = u16(section + 2 + 2*entry)
result = section + 2 + 2*count + offset
```

El original no comprueba NULL, índices ni límites. El C conserva la aritmética
unsigned de 32 bits. Las validaciones de un parser offline son una capa aparte.
El contrato de estas funciones C usa direcciones de SDRAM para secciones,
operandos y objetos. El resolvedor se verifica con máscaras que devuelven una
sección válida; pasar el fallback signed como dirección no constituye un caso
de sección válido y puede salir del dominio de `hal_mem`.

## A001 y solicitud de animación

`0x8C097E5A` recibe operandos en r4, objeto en r5 y un contexto no consumido en
r6. Lee `u8(object+0x438) & 2`. Cuando el bit está activo, lee el primer word del
operando y llama a `0x8C0825E4` con `state=object+0x268`.

El helper realiza estos efectos, en orden:

1. `u16(state+0xC) = animation`;
2. lectura `u32(state+8)`;
3. escritura del valor leído con el bit `0x08` activo;
4. retorno cero.

El handler devuelve uno incluso cuando el gate está cerrado. El dispatcher en
`0x8C09642A–0x8C09643A` toma el nibble bajo del retorno, lo multiplica por dos y
avanza el cursor: ese uno significa un word de operando consumido.
La decodificación de Sec10 ocurre después; el helper solo solicita el cambio.

## A01B y A01C

A01B (`0x8C098A54`) recibe cursor de operandos, objeto y contexto. Lee dos
halfwords; si `u16(operands+2) & u8(object+0x281)` no es cero, llama a la hoja
`0x8C097D08`. Esa hoja escribe el primer valor en `u16(object+0xF2)`, salvo
`0xFFFF`, que activa bit 2 de `u8(object+0x438)`. A01B retorna 2 en ambos
caminos. La matriz SH-4/C cubre 2.048 entradas de gate/máscara/valor y los
65.536 valores posibles de la hoja.

A01C (`0x8C098AAE`) consume tres words y retorna 3. Guarda los dos primeros en
`object+0x442/+0x444`; convierte el tercero a float, lo multiplica por el
float de `object+0x94`, aplica `FTRC` y escribe la mitad baja del resultado en
`object+0x446`. Finalmente activa bit 1 de `object+0x46C`. La comparación
abarca todos los 65.536 multiplicadores u16, factores fraccionarios positivos
y negativos, cero, overflow, infinito y NaN. El ASM usa `FR2`, `FR3` y `FPUL`,
que se consideran clobbers volátiles en esta función.

A024 y A02C también llaman a `0x8C097D08` cuando se cumple su umbral. A024
compara `u16(operands+2) <= u16(object+0x400)` como unsigned; retorna 2. A02C
desplaza el segundo operando a los 16 bits altos y compara su patrón signed
contra `s32(object+0x1C)`; retorna 2. La matriz cubre los 65.536 umbrales de
cada función y los bordes signed/wrap de A02C.

A06A (`0x8C09BE06`) lee siempre el primer operando y calcula el lado como
`(u32(object+0xDC) & 0xC) >> 2`. Si bit 0 está activo en
`u16(0x8C27CBB6 + side*0x1F8)`, llama a la hoja compartida de A01B; retorna 1.
La matriz cruza los cuatro lados con los 65.536 words posibles de cada gate.
A06B (`0x8C09BE64`) usa la misma selección de lado y tabla, hace
read/OR/write de bit 1 y retorna cero. Se compararon todos los 65.536 valores
iniciales del word para los cuatro lados.

A080 (`0x8C09CC98`) consume dos words y retorna 2. Resuelve el contexto con
`uni_interp_resolve_slot`; si `u32(context+0x498) & 0x20`, compara
`u16(context+0xEC)` con el segundo operando y, si coincide, aplica el primero
mediante `0x8C097D08`. Pasó 131.078 casos, incluyendo las dos ramas del
resolver, el dominio completo u16 del gate y selectores que no coinciden.

A029 (`0x8C0991BE`) actualiza estado posicional, evalúa límites y devuelve los
controles `0x20`/`0` o ejecuta los finalizadores. El cuerpo C pasó cinco rutas
comparadas, incluyendo las dos ramas del gate del resolver y la finalización
con el gestor de cola válido (`object+0xDC = 0x100`, contador `0x8C217FCC = 0`).
Sus ocho callees pendientes se ejecutan como SH-4 original mediante
`UniSec4Calls`; A029 permanece parcial hasta recuperar esas dependencias.

## A028 y reinicio del cursor

La tabla `0x8C12B0B0[0x28]` contiene `0x8C099166`. El handler recibe
r4=cursor de operandos, r5=objeto, r6=contexto no usado. Guarda r4 en +3FC.
Si `u8(object+438) & 0x04` llama a 095FD6; en otro caso vuelve a leer el byte
y limpia la máscara 0x02. Devuelve 0x10; su nibble bajo es cero, por lo que
este retorno no consume operandos.

095FD6 copia u32 +3FC a +3F8, lee/limpia 0x04 del byte +438, vuelve a
leer/activa 0x02 y escribe cero en u16 +404. Al retornar, r0 conserva el
offset 0x404; el C lo conserva aunque A028 no utiliza ese valor.
Cada función pasó 1.024 casos: los 256 bytes de flags por cuatro valores de
cursor, incluyendo cursores impares. Son fixtures sintéticos que verifican
el handler; no demuestran la ejecución de cada A028 presente en un UNI.

## Verificación contra ejecución del original

`recomp/tools/verify_uni_resolvers.cpp` carga el binario local y ejecuta los
targets configurados mediante el intérprete SH-4 de dream-recomp. El C usa la HAL.
Se restaura el objeto entre ambas ejecuciones.

Resultado del lote inicial: **23.551 comparaciones PASS** de retorno, lecturas y escrituras
externas (dirección, ancho, valor y orden dentro de cada grupo), y estado final
del objeto. La revisión de ASM confirma además el orden entre lecturas y
escrituras. Se excluyen instrucciones/pools y tráfico de pila temporal del
contrato de la HAL; el C no reproduce la pila ABI guest.

La matriz incluye los 256 bytes de remapeo, máscaras individuales y combinadas,
precedencia, IDs con bits altos, offsets superiores a `0x7FFF`, gates abiertos
y cerrados, IDs de animación `0/80/93/0x7FFF/0x8000/0xFFFF` y truncado u16.

El getter `0x8C0BCFEE` también está recuperado como
`uni_read_external_combat_parameter`: registros de 18 bytes, byte-swaps en
campos 0–13, extensión de signo en 10–15 y dos lecturas u16. Pasó 13.064
casos; el total actual del comparador de resolvers es **36.615 PASS**.
El sidecar Ash muestra los 64 registros Sec3[0] con offset, ancho, signo y
valor crudo. Capturas controladas de Ash 88 contra Kim/Oswald enlazan los
campos leídos con sus PCs, la caja Sec10 y el acumulador previo a aplicar vida.
La vida observada varía por defensor aunque Sec3 y la caja sean iguales.
Ver [la continuación runtime](../../research/animation/ash-versus-uni-2026-10-01.md).

```sh
CCACHE_DIR=/tmp/kofxi-ccache cmake --build build/recomp --target kofxi_verify_uni_resolvers --parallel 8
build/recomp/kofxi_verify_uni_resolvers decrypted/ax3201p01.fmem1.dec
```

La biblioteca decomp también compila con C99 y `-Wall -Wextra -Wpedantic -Werror`.
Desde 2026-10-09, el runtime tiene sustitución C opt-in por función para
diagnóstico. `KOFXI_C_FUNCS=uni_normal_attack_is_far` enruta llamadas directas e
indirectas a `0x8C07FF10` por el adapter C y registra selección/entrada en
stderr. Ese adapter toma r4/r5, enlaza la RAM de `DcMemory` con HAL y devuelve
por r0. Las demás funciones recuperadas siguen sin sustituirse, y no hay aún
adaptadores que cubran todas las firmas, pila, FPU y registros vivos.

La primera corrida real se comparó con una partida baseline nueva desde la
misma especificación, semilla y flash. Durante 119 muestras los estados
observados y los eventos de acción/contacto/contadores coinciden; los dos
objetos de jugador capturados son idénticos en sus 0x600 bytes. El C no emite
los 14.561 eventos de instrucciones `distance_predicate` del SH-4; las
diferencias de ciclos guest y `pc_context` se informan por separado. No se
afirma igualdad de toda la RAM ni de dispositivos. Informe:
[`ash-88-manual-c-selector-2026-10-09.json`](../../research/runtime/ash-88-manual-c-selector-2026-10-09.json).
El comparador reproducible es `scripts/compare_recomp_manual_c.py`; el runner
registra `KOFXI_C_FUNCS` en los metadatos:

```sh
KOFXI_C_FUNCS=uni_normal_attack_is_far python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/ash-close-hit.toml --frames 120 --headless \
  --uni-probe rom_samples/personajes/0004_0000.UNI --uni-first 0 --uni-last 119 \
  --out artifacts/uni-decomp/ash-versus/f3-c-routing-active-REPRODUCE
python3 scripts/compare_recomp_manual_c.py \
  artifacts/uni-decomp/ash-versus/f3-c-routing-baseline-2026-10-09 \
  artifacts/uni-decomp/ash-versus/f3-c-routing-active-REPRODUCE \
  --out docs/research/runtime/ash-88-manual-c-selector-2026-10-09.json
```

## Evidencia runtime y continuación

[La captura nativa](../../research/animation/uni-native-first-chain-2026-09-30.md)
observó el resolvedor, A001 y la decodificación de Ash `88 → Sec4[60] → anim80`.
La receta se repitió con una traza idéntica y se amplió a Ash 95 y a Kim.

A028, las dependencias alcanzadas y `0x8C082D78` ya están recuperadas y
comparadas para los registros de Ash 80/81 y una matriz sintética. Otros tipos
de callback siguen sin verificar. La atribución universal de significado a
los campos, unidades y efectos de daño/stun/cancel continúa abierta.

## Selección cercana/lejana de ataques normales

Ocho dependencias adicionales están en C, con una función por original:
0BCEE8/0BCF20 resuelven parámetros externos (campo de descriptor +34);
0A3614/0A3644 seleccionan el lado rival, conservando el fallback original de
lado inválido; 0A377A/0A37B8 resuelven contextos; 0A422E obtiene la separación
horizontal; 07FF10 compara con el parámetro 5 del personaje.

0A422E convierte la diferencia de dos posiciones signed16 a float, aplica
fabs y ftrc. El C usa absoluto unsigned: todo el dominio de diferencias
(magnitud máxima 65.535) es exacto en binary32. La comparación SH-4 usa FPSCR
inicial cero. Ghidra exportó esta función como `void` y omitió la aritmética
FPU; el retorno y el orden de accesos se recuperaron del ASM.

07FF10 recibe objeto y máscara u16. Obtiene el selector de u16 +EA, pero el
getter 0BCF20 trunca selector e índice a u8. Usa índice 5, lee el descriptor
u32 +DC y obtiene distancia horizontal. Las máscaras 0100/0200/0400/0800
seleccionan columnas 0/1/2/3 con prioridad; sin ellas elige columna 0.
Retorna uno cuando `distance >= 2*u16(record + 2*column)`, cero en otro caso.
El original no protege el puntero NULL de un registro ausente.

En ROM, los registros de 24 bytes 129798 (acción 88) y 1297B0 (89) comparten
máscara de botón 0100; flags 0400 exige que 07FF10 devuelva cero y 0800 exige
uno en el matcher 07F724. Ash usa umbrales 106/106/116/116 en el dump de esta
sesión. El registro de parámetros reside en 8CD31608; su origen no se etiqueta
Sec3 sin demostrar esa relación por bytes y carga.

La matriz añadida incluye 256 remaps, 2.305 casos del getter (truncamiento,
centinela FFFF y tabla NULL), seis casos de lado, 16 descriptores por helper,
1.024 distancias con límites signed16 y 8.192 predicados con máscaras simples
y combinadas. Ver el informe de Ash para los valores de las capturas nativas.
