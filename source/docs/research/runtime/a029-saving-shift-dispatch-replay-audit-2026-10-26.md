# R01 — Replay Saving Shift con dispatcher C opt-in

Fecha de auditoría: 2026-10-26. Se documentan los artefactos del replay de
Saving Shift disponibles en los directorios `...20261102-01`; sus nombres se
conservan literalmente. Resultado acotado: el dispatcher C recibió llamadas
efectivas al componerlo detrás de la cola C en esta receta, y los observables
comparados coinciden con el control. No se retira ningún bridge ni se cierra
R01.

## Identidad y receta

- Escenario local preservado:
  `recomp/scenarios/a029-resource-oswald-saving-shift-2000.toml`, SHA-256
  `27acd0c0529a7b631d2078dfa1de489e5ea034c976a0e02b7da5d77ee916ff2c`.
  Ambos runs produjeron el mismo `scenario.native` (159 bytes; SHA-256
  `50f7650cc8410ab53a11c201cb87d36ef556c1f4b8fc5111971304eb34ad35bf`): 3000
  frames, los mismos equipos/órdenes y las acciones Saving Shift del escenario.
- Ejecutable Windows idéntico en ambos: SHA-256
  `2b914ad8b3670dda98bb239207b8a1230ccc463320265a6300b66e342fb0ffee`.
- Control: `artifacts/versus/a029-saving-shift-dispatch-control-20261102-01/`,
  `KOFXI_C_FUNCS=none`.
- Candidato: `artifacts/versus/a029-saving-shift-dispatch-candidate-20261102-01/`,
  `KOFXI_C_FUNCS=uni_a029_event_dispatch`. Es el opt-in existente para
  `0x8c08258c`, no una selección por defecto ni `all`.
- Ambos metadatos registran `status=complete`, `returncode=0`, `ready=true` y
  3000 frames. La ROM UNI referenciada por la receta/probe anterior es
  `rom_samples/personajes/0006_0001.UNI`, SHA-256
  `73a93b313a6f208fe0a604585e05488971d53552ad026b550acc8490aa029fc9`.
- Reproducción desde PowerShell en la raíz del repositorio:

  ```powershell
  $env:KOFXI_C_FUNCS = 'none'
  python scripts/run_recomp_versus.py --headless --scenario recomp/scenarios/a029-resource-oswald-saving-shift-2000.toml --frames 3000 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --out artifacts/versus/a029-saving-shift-dispatch-control-20261102-01
  $env:KOFXI_C_FUNCS = 'uni_a029_event_dispatch'
  python scripts/run_recomp_versus.py --headless --scenario recomp/scenarios/a029-resource-oswald-saving-shift-2000.toml --frames 3000 --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --out artifacts/versus/a029-saving-shift-dispatch-candidate-20261102-01
  ```

## Resultado observado

El `stderr.txt` del candidato registra la selección explícita y:

```text
kofxi C a029_context_08258c: entries=21097 returns=21097
kofxi C a029_event_dispatch: entries=20 returns=20
kofxi C a029_event_dispatch origin_08258c=20 expected_pr=8c0825ba
```

Esto demuestra 20 entradas y retornos efectivos al dispatcher C desde el sitio
de llamada del bucle `08258C` en este replay. No permite atribuir esas 20
entradas a un callsite concreto dentro de `0A2060` ni afirmar que cubran las
cuatro rutas pendientes.

Comparación byte por byte control/candidato:

| Artefacto | Bytes | SHA-256 (ambos) |
|---|---:|---|
| `scenario.native` | 159 | `50f7650cc8410ab53a11c201cb87d36ef556c1f4b8fc5111971304eb34ad35bf` |
| `events.ndjson` | 1,832,081 | `80fc5cd6d2334ee909579c01b58d9d0324236b5f30162a750620122e35067204` |
| `console-flash.bin` inicial | 131,072 | `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958` |
| `console-flash-final.bin` | 131,072 | `ed106e7df7222ad263e902819e5e65461ad80f27a9128c4157ed254ce29c1283` |

Los 3206 registros de eventos son idénticos; contienen 3000 samples, y el
último corresponde al frame 9029 (el primero es 6030). Ambos runs usaron la
misma identidad inicial y terminaron completos. No se generó una captura de
huellas de render ni un artefacto de audio comparable en esta receta.

Como evidencia independiente y limitada del mismo input, la traza instrumentada
previa está en
`artifacts/versus/a029-resource-oswald-saving-shift-postcall-replay-20261030-01/`.
Su `scenario.native` y `events.ndjson` tienen los mismos hashes indicados arriba;
su `uni-probe/events.ndjson` (371,105,834 bytes; SHA-256
`40aecee39ee354bfb8c50105f56475c407d359cd20fd974a6e8cf5d442f1c4d8`) registra
nueve llamadas `0A2424→0A377A` y nueve `0A242E→0C6338`. Esa traza corresponde al
run anterior con `KOFXI_C_FUNCS=none`; no es un log UNI del candidato. La igualdad
de eventos de Versus no enlaza esas 18 llamadas con las 20 entradas C, por lo que
no se hace esa atribución.

## Alcance y siguiente trabajo

El resultado extiende la evidencia de ejecución del override compuesto en esta
receta y de igualdad de eventos/flashes frente al control. Es una comparación
del mismo runtime y el mismo ejecutable, no referencia SH-4 independiente, no
aceptación temporal (R04), ni equivalencia global del dispatcher. No cambia los
estados por función del manifiesto.

Los fixtures guest para `0A23FE`, `0A24C8`, `0A24EE` y `0A24F8` siguen ausentes.
La traza previa muestra solo las dos fronteras ya conocidas, nueve veces cada
una; la ausencia en esta receta no prueba inalcanzabilidad. Mantener originales
los callees y el dispatcher por defecto, preservar el escenario y buscar una
fuente de captura natural que alcance las guardas completas pendientes, sin
repetir variaciones negativas equivalentes ni fabricar estados guest.

### Revisión de capturas manuales locales disponibles (26-oct)

También se revisó la grabación más reciente presente en
`artifacts/freeplay-windows/20261026T121123.952556Z/`. `launch.json` la identifica
como `mode=freeplay`, `recording=true`, `automatic_versus_driver=false`, con el
mismo ejecutable que los replays y flash inicial SHA-256
`7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`. Su CSV
contiene 632 frames (SHA-256
`f3566364db58b78e912be2968439d6ffde81d4820ae038b99643c520b13a0157`) y el log
632 filas de frame (SHA-256
`166b689d16f7522a992f8dd1d7766532ec49aef79105810263bbe02386a8d245`).

El log sale de la pantalla inicial a menús (`scene=0x7`, `0x70201`,
`0x2010300`, `0x3000301`), pero en los 632 samples ambos slots siguen con
`char_id=255`, `action=65535`; no entra a combate ni hay objetos luchador
observados. Por tanto, esta grabación no ofrece un estado de A029/`0A2060` para
el diferencial ni para los cuatro callsites. Es una limitación de esta fuente,
no prueba de inalcanzabilidad.

La grabación manual anterior de Gato ya documentada en
`a029-resource-manual-gato-input-audit-2026-10-30.md` sí alcanza la alternativa
de campo cero conocida (`SP+24=0x0800012A/0x08000128`, `object+1500=0`,
`table+220=0x100`), pero no las cuatro rutas restantes. No se repite: sus
3651 frames ya se reprodujeron e instrumentaron, y el resultado tampoco
proporciona una entrada nueva para esas guardas.

**Bloqueo vigente:** no hay en las capturas locales revisadas un estado natural
que satisfaga las guardas completas de `0A23FE`, `0A24C8` o `0A24EE` (y, para la
continuación, `0A24F8`). Se necesita una nueva grabación manual/natural que entre
en el combate y produzca una de esas ramas, o una fuente de captura natural
equivalente. Hasta entonces no fabricar estados guest, no reclasificar los
callsites como inalcanzables y no repetir escenarios que ya solo observan la
ruta de campo cero.
