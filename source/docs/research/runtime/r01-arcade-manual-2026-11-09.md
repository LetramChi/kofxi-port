# R01 — captura manual Arcade de los cuatro callsites resource-table (09-nov-2026)

**Alcance:** reproducir headless la grabación manual
`r01-manual-20261109-02`, trazar sus llamadas y capturar el estado de guarda
en los cuatro callsites pendientes de `0A2060`. **No cierra R01**, no retira
puentes, no crea fixtures y no acredita equivalencia con el original. Es la
primera captura natural de los cuatro sitios que el corpus versus/CPU no
alcanzaba.

## Identidad

| Dato | Valor |
|---|---|
| Grabación | `artifacts/arcade-runs/r01-manual-20261109-02` (commit `2c447f1`) |
| Entradas | 24 000 frames consecutivos, SHA-256 `6f741ef0c3f0396e77739ca027c5de549a11a15ee718d96fa8fe897ee51e8365` |
| `session.json` | SHA-256 `10d774842b866982d24805ce7551687fbbcfd3973c370c3009b5858a59d2af6d` |
| Seed RTC | `1`; flash unlocked inicial `7dff873d…`; flash AMD inicial `b5a41c37…` |
| ROM | `fmem1.dec` = `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` (resto del set original) |
| Binario | `build/recomp/games/kofxi/kofxi_boot`, SHA-256 `26b3ca0725ebfa8998d18357f3d387a5eb8ad2f4e3fa516abc29b35f28a72499` |
| Modo | Arcade vs CPU con selección manual; ventana al grabar, replay headless |
| Sonda UNI | `rom_samples/personajes/0004_0000.UNI`, calls-only, ventana `0..23999` |

## Método

Replay de la sesión completa con la sonda calls-only, sin observadores de
lectura/escritura:

```sh
KOFXI_UNI_TRACE_CALLS=8c0a23fe,8c0a24c8,8c0a24ee,8c0a24f8,8c0a2424,8c0a242e,8c0a2060,8c0a377a,8c0c6338 \
python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/r01-manual-20261109-02 \
  --headless --no-audio \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-calls-only --uni-first 0 --uni-last 23999 \
  --out artifacts/r01-arcade-manual-2026-11-09/replay-calls
```

La corrida terminó `complete` con 24 000 frames, **0 destinos sin traducir** y
**0 accesos sin mapear**. La traza registró **455 058** `guest_call`, de las
cuales 3 976 entran a `0A2060`, 450 163 a `0A377A` y 919 a `0C6338`.

## Llamadas observadas

| Sitio | Destino | Llamadas | Frames |
|---|---|---:|---|
| `0A23FE` | `0C6338` | **2** | 7939, 7941 |
| `0A24C8` | `0C6338` | **10** | 7699–7708 (consecutivos) |
| `0A24EE` | `0A377A` | **59** | 10289–23612 |
| `0A24F8` | `0C6338` | **59** | 10289–23612 |
| `0A2424` (control) | `0A377A` | 67 | 1857–23626 |
| `0A242E` (control) | `0C6338` | 67 | 1857–23626 |

Los cuatro sitios pendientes aparecen como *caller* real en la traza. Los dos
controles conocidos también se reproducen, lo que confirma que la sesión pasa
por las dos ramas de `0A2060` y que la observación no se limita a una sola.

## Estado de guarda capturado

Se capturó el **retorno** de la primera llamada de cada sitio
(`KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT=1` y
`KOFXI_UNI_TRACE_CALL_RETURN_CALLER=…`). El ancla de lectura es el marco de
`0A2060` en `0x8C00EE00`, el mismo que usó el informe de guardas; el snapshot de
retorno restaura ese marco y no el `SP` desplazado por los argumentos.

| Caller | Frame | `post_sp` | `SP+24` | `0x08000000` | `0x02000000` | `SP+132` | `u32[SP+132+1500]` |
|---|---:|---|---|---|---|---|---|
| `0A23FE` | 7939 | `0x8C00EDF4` | `0x48000109` | **sí** | no | `0x8C19FED8` | `0x8C191A20` (**≠ 0**) |
| `0A24C8` | 7699 | `0x8C00EDF4` | `0x4200030F` | no | **sí** | `0x8C19FED8` | `0x8C1917B0` (**≠ 0**) |
| `0A24EE` | 10289 | `0x8C00EDF8` | `0x42000103` | no | **sí** | `0x8C19B2AC` | `0` |
| `0A24F8` | 10289 | `0x8C00EDF4` | `0x42000103` | no | **sí** | `0x8C19B2AC` | `0` |

Estos valores coinciden con la cadena estática documentada:

- `0A23FE` es la rama **con** `0x08000000` y `u32[SP+132+1500] != 0`. Era el
  fixture que faltaba para la guarda `0A23D6`.
- `0A24C8/0A24EE/0A24F8` salen de `0A2464` (sin `0x08000000`) y su rama usa
  `0x02000000`; `0A24C8` toma el caso `!= 0` y `0A24EE/0A24F8` el caso `== 0`,
  en el mismo frame 10289.

### Validación del ancla en la misma sesión

Una corrida corta de ancla capturó el retorno temprano de los dos controles
(frame 1857). Con el mismo marco `0x8C00EE00` dio
`SP+24=0x08000109`, `SP+132=0x8C197594` y `u32[SP+132+1500]=0`, idéntico al
informe de guardas del mismo día. Eso valida la base del marco y la lectura en
esta grabación. La corrida de ancla se interrumpió después de esos dos
snapshots; por eso se registra como control parcial, suficiente para el ancla
pero no como sesión completa.

## Confirmación versionada

La captura se repitió en el Mac con
`scripts/capture_r01_guards.py` y sus guardas quedaron en
[`r01-arcade-guards-2026-11-09.json`](r01-arcade-guards-2026-11-09.json)
(commit `f4c5ac5`, corregido en `015b711`/`f4c5ac5`). El JSON reproduce la
tabla anterior leyendo desde el marco `0x8C00EE00`: `0A23FE` → `0x48000109`
con `SP+1500=0x8C191A20`; `0A24C8` → `0x4200030F` con `0x8C1917B0`;
`0A24EE/0A24F8` → `0x42000103` con `0`; controles `0A2424/0A242E` →
`0x08000109` con `0x8C197594` y `0`. Los valores de `post_sp` no sirven como
ancla porque los argumentos retirados desplazan el SP 12 bytes.

## Interpretación

La grabación manual **sí produce** los cuatro estados que el corpus versus no
alcanzaba. La diferencia no es de instrumentación: es de flujo. El Arcade con
selección manual carga el estado que el arranque built-in y los escenarios
versus no reproducen.

Con esto, el bloqueo de R01 cambia de naturaleza: ya no falta «encontrar el
estado», sino **fijarlo como fixture y contrastarlo**. Los cuatro callsites
tienen ahora una llamada natural y un estado de guarda reproducible a partir de
entradas versionadas.

## Límites

- Es **una** sesión Arcade, un equipo y una selección manual. No demuestra que
  los cuatro sitios sean alcanzables en todo el juego ni con otros personajes.
- Los snapshots son de **retorno** de la primera llamada de cada sitio, no del
  instante exacto de la instrucción. Sirven para las guardas, no para un
  diferencial de registros volátiles.
- `calls-only` observa fronteras de llamada; no prueba que el cuerpo interno de
  `0C6338`/`0A377A` ni todos los callees hayan ejecutado su ruta correcta.
- No hay todavía fixture formal, contrato de cada dependencia ni comparación
  contra una implementación C. **R01 sigue abierto** y los cinco puentes
  semánticos siguen en pie.
- La corrida de ancla quedó incompleta (interrumpida tras el frame 1857); el
  resto de la evidencia principal es una sesión completa.

## Evidencia y artefactos

Los artefactos completos están en
`artifacts/r01-arcade-manual-2026-11-09/` (ignorado por git). Para no agotar el
disco se conservaron:

| Fichero | SHA-256 | Nota |
|---|---|---|
| `evidence-summary.json` | ver copia versionada | Resumen de conteos, guardas y hashes |
| `replay-calls-uni-trace.ndjson.gz` | `292f484b…` (traza sin comprimir) | Traza calls-only de la sesión completa |
| `replay-returns/uni-probe/return-*.json` | ver resumen | Metadatos de los cuatro snapshots |
| `replay-anchor/uni-probe/return-*.json` | ver resumen | Control de ancla parcial (frame 1857) |

Se eliminaron keyframes, audio, `events.ndjson` externos y las imágenes `.ram`
de 16 MiB; todas son regenerables desde `inputs.csv` y `session.json`
versionados. La copia versionada del resumen es
[`r01-arcade-manual-2026-11-09.evidence.json`](r01-arcade-manual-2026-11-09.evidence.json).

## Siguiente

1. Convertir los cuatro snapshots en fixtures de contrato con RAM+`Ctx`,
   empezando por `0A23FE` (la guarda `0x08000000` + `SP+1500 != 0`).
2. Contrastar cada contrato contra el cuerpo C/override que corresponda y
   registrar diferencias de accesos, ciclos e IRQ.
3. Repetir el replay con entradas C confirmadas y comparar RAM/VRAM/`Ctx`
   contra el binario sin overrides.
4. Mantener R01 abierto hasta que exista ese diferencial y se retiren los
   puentes semánticos correspondientes.
