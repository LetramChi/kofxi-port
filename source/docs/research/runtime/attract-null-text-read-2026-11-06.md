# Lectura nula del modo attract: causa y veredicto (6-nov-2026)

## Síntoma

La corrida anterior de rendimiento registró dos `read8` a `0xFFFFFFFF` en el
modo attract (`--press` desactivado). El aviso del runtime da el último límite
de llamada (`pc 0x8C0E8CBE`), no la instrucción exacta. Este informe identifica
la instrucción, el objeto, el origen del puntero y el efecto.

## Reproducción determinista

El intento inicial no reproducía porque el `settings.txt` del usuario había
quedado en `mode=versus`: un arranque sin `--mode` ejecutaba el perfil Versus,
no el attract. Con `--mode arcade`:

```sh
env DREAM_STOP_ON_UNMAPPED=1 KOFXI_SAVE_DIR=<dir>/save \
./build/recomp-vk/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 \
  --mode arcade --max-frames 20000 \
  --flash recomp/saves/kofxi_console_flash.bin \
  --settings <dir>/settings.txt --report <dir>/report.txt
```

Reproduce a frame 13718 (el frame varía con la fase del attract; el anterior
fue 5386). Artefactos: `artifacts/modes-perf/20261106-null-read7/`.

## Instrucción y cadena

```
pc 0x8c0e8cbe (último límite)   instrucción real 0x8c0e8cf8
r3 = 0 (obj+0x208), r0 = 0xFFFFFFFF
0x8c0e8cf8: mov.b @(r0,r3),r4   -> r4 = *(s8*)(NULL - 1)
```

Cadena guest: `8C0E8B8C ← 8C0E46C4 ← 8C0E24E4 ← 8C0744E0 ← 8C079B80 ←
8C05B40E ← 8C05AA44`. `8C0E46C4` despacha por tabla `0x8C131D88` con el índice
del objeto; el manejador recibe `(índice, f1(índice), objeto)` y llama a
`8C0E8B8C`.

## Por qué el puntero es NULL

`uni_8c0e23bc` (4C, `decomp/kofxi/src/uni.c:1978`) inicializa el objeto con:

```c
write32(actor + 0x208, 0);
write8 (actor + 0x21C, 0xFF);
```

Es decir, **el propio juego deja el puntero a NULL y marca el objeto como “sin
texto”**. Poco después asigna un texto válido. La sonda
`KOFXI_TEXT_PROBE=1` (hook de entrada a `0x8C0E8B8C`, sólo lectura, tope de 16
avisos) lo muestra en `artifacts/modes-perf/20261106-null-read8/run.log`:

```
text handler: frame 7826 index 0 object 8c19a970 text 8c7734aa length 170 marker 74
text handler: frame 7834 index 0 object 8c19a970 text 00000000 length 0  marker 74
```

El objeto tenía texto (`0x8C7734AA`, prefijo de longitud 170) y pasó a NULL en
una reinicialización, pero el manejador se siguió llamando. `8C0E24E4` incluso
detecta el NULL y escribe `0xFF` en `+0x21C`, pero después invoca igualmente
`8C0E46C4` → `8C0E8B8C`, que lee `p[-1]` sin comprobar.

## Veredicto

- **No es un hueco del port**: la instrucción, la estructura y el NULL son del
  binario original; no los introduce ningún override C.
- El runtime devuelve 0 para el acceso no mapeado y el juego continúa. Con ese
  0 el manejador trata la cadena como vacía y la corrida sigue miles de frames,
  sin trampa ni fallo.
- Es una **ruta latente del guest** en el attract (objeto de texto
  reinicializado mientras un dibujo de texto sigue en vuelo), no una lectura
  que haya que “arreglar” sembrando el campo.
- No se ha comparado con hardware original: queda sin verificar qué devuelve
  el SH-4 al leer `0xFFFFFFFF` en P4. Si devolviera otra cosa, cambiaría el
  valor de esa rama, no la existencia de la lectura.

## Implicaciones

1. Mantener el contador de accesos sin mapear visible; no enmascararlo.
2. El `pc` del aviso sigue siendo el último límite de llamada. Para señalar la
   instrucción exacta hace falta que el emisor escriba `c.pc` por bloque (o un
   `instruction_pc` bajo variable de entorno); no se ha implementado.
3. `KOFXI_TEXT_PROBE=1` queda como sonda acotada y documentada. No altera el
   estado: no escribe RAM ni sustituye funciones.

## Lección de reproducibilidad

Un `settings.txt` persistente puede cambiar el flujo de un arranque sin flags.
Se añadió un aviso `launch: effective mode … (flag|settings)` al inicio para que
la corrida diga qué modo ejecuta. Las recetas de diagnóstico deben pasar
`--mode arcade` explícito.
