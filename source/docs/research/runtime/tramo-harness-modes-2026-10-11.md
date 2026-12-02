# Modos de harness del tramo de solicitudes: estado verificado (11 octubre 2026)

Reejecutados sobre el arbol actual para comprobar que los adaptadores y sus modos **existen y
pasan**, que es lo que el plan pide para el tramo. Verificador
`build/recomp/kofxi_verify_uni_scene_transition`, snapshot real
`artifacts/uni-probe-8c06e3a8/entry-8c06e3a6-0.ram`:

| modo | resultado |
|---|---|
| `--request-transfer-abi` | PASS 288 casos (144 de poll de entrada): devolucion, accesos ordenados, RAM completa y **Ctx completo** (r0-r15, r_bank, pc, pr, sr, T, gbr, mac, fpul, fpscr, ciclos, next_event); IRQ/RTE no cubiertos |
| `--request-send-abi` | PASS 20 casos (10 escenarios x 2 semillas): 16 llamadas de cinco argumentos con la palabra de cola en pila, 12 a 0x8C0320DC, 8 informes, 12 transferencias y 8 segundas llamadas, 8 casos con el bump de system+40 |
| `--request-confirm-abi` | PASS 32 casos con SR/IMASK y T desincronizado, incluidos 0xFFFFFFFF/0x80000000 |
| `--request-consumer` | PASS (1313 accesos, puente real 1) |
| `--request-completion` | PASS (61 accesos, puente real 1) |
| `--request-consumer-abi` | PASS (state=1 transfer=0 send=1 report=0, Ctx completo, SR y marco comparados) |
| `--request-consumer-directed` | PASS con fixtures 0, 3, 255 y 0x01020304 |
| `--request-transfer` | PASS 2688 casos (limites con signo, envoltura de contador, solapes) |
| `--request-queue` | PASS 1200 casos dirigidos (deshabilitado/lleno/contador/cursor/capacidad, alias de entradas, guardas de recurso) |

Uso correcto de los modos que piden argumentos: `--request-consumer-directed <snapshot> <fixture>`
(con solo el snapshot cae en el modo de keyframes y aborta con "Invalid keyframe RAM size", que es
un error de invocacion, no del arbol).

**Selector de linea base traducida**: `KOFXI_C_FUNCS=none` (y `0`) elige la linea base pura en el
mismo binario, y es el lado base de todas las comparaciones de esta sesion. **Evidencia de entrada
del tramo**: los eventos `override_entry`/`tramo_callee` de la sonda, medidos en la corrida de
movimiento (53.744 entradas a cuerpos C; 5.103 despachos al tramo). **Activacion por defecto**:
`uni_manual.cpp` mete el tramo y el lote de movimiento transcrito en el arranque, y lo registra en
`stderr` ("default boot configuration, request tramo and the transcribed movement batch adapted").
