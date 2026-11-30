# El Sec4 interpretado en C, verificado contra el guest **con un A01C** (22-oct-2026)

> Paso del frente **F2** ("Sec10/Sec4 suficientes para el primer recorrido"):
> el intérprete del Sec4liftado a C (`uni_interpret_sec4` en
> `decomp/kofxi/src/uni.c`) se compara con el SH-4 original sobre un estado
> real, y ahora esa comparación incluye una acción **con A01C** (el ataque
> aéreo, que es justo el opcode que la nota anterior
> [`sec4-parse-and-a01c-2026-10-22.md`](sec4-parse-and-a01c-2026-10-22.md)
> dejó como el parámetro misterioso).

## 1. La comparación

El arnés de equivalencia (`recomp/tools/verify_uni_resolvers.cpp`) corre el
script del Sec4 con el intérprete C y con el guest, desde el mismo estado, y
compara **el valor devuelto y todo el tráfico de memoria**:

```text
RESULT SEC4_COMPARE actor=8c19711c context=8c1906a0 stop=returned
        instructions=4322 original_r0=000003e9 lifted_r0=000003e9
        memory_mismatches=0
```

## 2. El fixture: un estado real **con A01C**

El fixture sale de una captura del arnés de versus con el probe:

1. el guion `recomp/scenarios/ash-air-attack.toml` (caminar, saltar y golpear
   en el aire) ✓;
2. una `[[captures]]` en el frame de pelea en que el ataque aéreo está
   activo ✓ → el volcado de RAM de 16 MiB ✓;
3. `scripts/export_uni_fixture.py` → el `fixture.txt` (el actor y las cinco
   secciones del UNI) ✓.

```bash
python3 scripts/run_recomp_versus.py --headless \
    --scenario recomp/scenarios/ash-air-attack.toml \
    --uni-probe fs_extracted/0004_0000.UNI --uni-first 0 --uni-last 399 \
    --out /tmp/opencode/mot/fix
python3 scripts/export_uni_fixture.py /tmp/opencode/mot/fix/uni-probe

KOFXI_VERIFY_SEC4_INTERPRETER=1 \
KOFXI_VERIFY_SEC4_RAM=/tmp/opencode/mot/fix/capture-196-a01c-air.ram \
build/recomp/kofxi_verify_uni_resolvers decrypted/ax3201p01.fmem1.dec \
    /tmp/opencode/mot/fix/uni-probe
```

**Por qué esta comparación cubre el A01C**: el A01C escribe en
`object + 0x442` ✓, y el actor del fixture es `0x8c19711c` con 1536 bytes
comparados (`0x8c19711c..0x8c19771c` ✓) → **la escritura del A01C cae
dentro de la ventana comparada** ✓✓✓. Si el C y el guest difieran en ella,
el arnés lo vería.

## 3. Lo que esto cierra

- El intérprete del Sec4 en C **coincide con el guest** en un estado real con
  A01C: mismo valor de retorno y **cero** discrepancias de memoria ✓.
- Con el parseo estático (la tabla de operandos por opcode ✓), el Sec4 ya se
  puede **leer** sin ejecutar nada ✓ → la acción → entrada → script → A01C es
  un camino cerrado en los datos ✓.

## 4. Lo que sigue abierto

- **[P]** La comparación usa **un** estado con A01C. Cubrir el resto de los
  opcodes (A002, A003, A029, A05C...) con estados reales exige el mismo
  trabajo por opcode: un guion que lo dispare, una captura y un fixture.
- **[P]** El Sec4 **sigue corriendo como guest** en el recom: el intérprete C
  está verificado pero no conectado (el plan lo llama "interpretación de
  Sec4 en C" ✓). Conectarlo es un paso de integración, no de análisis.
- **[P]** `object + 0x442` (el valor que escribe el A01C) sigue sin nombre
  propio: es un parámetro de la acción, con el mismo valor (23/24/25) para
  todos los personajes ✓, y no es el registro de daño ✓ (medido ✓).

## Nota de método

El estado es del **recomp** (el guest es el código original del juego ✓, que
corre en el intérprete de desarrollo ✓). La comparación es C contra el
SH-4 original, no contra el Dreamcast.
