# Captura manual de Arcade para R01 — especificación

**Objetivo:** grabar una sesión Arcade manual que reproduzca el estado de
recursos que el corpus versus no alcanza. Buscamos una llamada desde
`0A23FE`, `0A24C8`, `0A24EE` o `0A24F8` dentro de `0A2060`, o un estado con
`actor+1500 != 0` y la guarda `0x08000000` activa.

No hace falta que veas nada raro en pantalla: el análisis se hace después por
traza. Lo importante es **jugar variado** y dejar que el juego pase por
selección, entrada y combate real.

## 1. Requisitos

- Build del recomp con ventana (`make recomp-build` o el build MSVC/Windows).
- ROM original (no el mod bilinear). El manifiesto fija
  `ax3201p01.fmem1.dec` con SHA-256 `6374d8cf…`; `make verify-rom` lo
  comprueba.
- La flash unlocked que ya usa el runner:
  `recomp/defaults/kofxi_unlocked_console_flash.bin`.
- No uses ni sobrescribas la save de Fightcade. El grabador crea su propio
  `save/` aislado.

## 2. Comando de grabación

Linux (desde la raíz del repo):

```sh
python3 scripts/run_recomp_arcade.py \
  --record \
  --out artifacts/arcade-runs/r01-manual-20261109-01 \
  --max-frames 24000
```

Windows (build MSVC):

```powershell
python scripts\run_recomp_arcade.py `
  --record `
  --binary build\recomp-win-window\games\kofxi\kofxi_boot.exe `
  --out artifacts\arcade-runs\r01-manual-20261109-01 `
  --max-frames 24000
```

Notas:

- **No** pongas `--headless`: la grabación necesita ventana.
- `--no-audio` es opcional; no afecta a la captura de inputs.
- Si la ventana se cierra antes, la grabación termina igual; `--max-frames`
  solo pone un techo. 24 000 frames (~6 min 40 s) dejan margen para arranque,
  selección y 60–90 s de combate; 8 000 se quedaban cortos.
- El grabador copia la flash unlocked a `console-flash-initial.bin` y crea
  `inputs.csv` + `session.json`. No edites esos archivos.

## 3. Qué hacer en la ventana

1. Espera el arranque de Atomiswave/BIOS.
2. Inserta moneda (`5` o el botón de coin configurado) y pulsa Start
   (`Enter`).
3. Entra a **Arcade vs CPU** (P1 contra la máquina, no Versus P1 vs P2 ni
   Training) y elige un equipo manualmente. Sugerencia: **Ash / Oswald / Shen
   Woo**, que es el equipo de los escenarios A029, o el equipo que uses
   normalmente.

   Es importante que sea el **flujo Arcade**: la selección/entrada manual es
   la que carga la tabla de recursos que el corpus versus no reprodujo. No
   hace falta un segundo jugador humano.

   **Silber (opcional):** si el save unlocked te deja elegirlo en Arcade,
   graba también una run con Silber. Magaki no hace falta; es boss y requiere
   una memoria específica.
4. Juega un combate real. Haz, en este orden y sin prisa:

| Acción | Input de juego | Para qué |
|---|---|---|
| Guardar | mantener atrás | blockstun real |
| Saving Shift en hit | **A+C** durante hitstun | ruta de hit (ya conocida) |
| Saving Shift en block | **A+C** durante blockstun, pronto | ruta de block (49→70→64) |
| Guard cancel roll atrás | guardia + **A+B** + atrás | ruta de roll (49→62) |
| Guard cancel roll adelante | guardia + **A+B** + adelante | ruta de roll (49→61) |
| Guard cancel blowback | guardia + **E** | ruta de blowback (49→167) |
| Tag / cambio | **E** con compañero | recursos de tag |
| Quick Shift | **B+D** | otra ruta de recursos |
| Proyectiles/efectos | especiales del personaje | efectos con `actor+1500` |
| Recibir golpe | dejar que el rival conecte | hitstun/recursos |

5. Repite un poco: bloquea, deja que te golpeen, haz el saving shift y los
   guard cancels. No importa ganar o perder.
6. Cuando hayas jugado 60–90 segundos (o llegues al límite), cierra la
   ventana con Escape. El grabador escribe la sesión.

### Variante recomendada: 2–3 grabaciones cortas

Si puedes, graba tres carpetas separadas:

- `r01-manual-...-hit`: saving shift en hitstun.
- `r01-manual-...-block`: block + saving shift/guard cancels.
- `r01-manual-...-projectile`: especiales/proyectiles y tag.

Es más fácil correlacionar después.

## 4. Qué se genera

Dentro de `artifacts/arcade-runs/r01-manual-.../`:

```text
inputs.csv
session.json
console-flash-initial.bin
console-flash-final.bin
save/aw_bios_flash.bin
report.txt
```

No borres `session.json` ni `console-flash-initial.bin`: son la identidad de
la grabación (seed RTC y flash inicial). Si algo falla, conserva también
`report.txt`.

## 5. Qué hacer al terminar

- Copia/zip de la carpeta completa `r01-manual-.../`.
- Déjala en el repo o dime la ruta.
- Anota, si te acuerdas, en qué momento hiciste el saving shift o el guard
  cancel (por ejemplo, “primer combate, ~20 s”). No es obligatorio; la
  traza lo puede encontrar.

## 6. Qué haré yo con eso

1. Reproducir la sesión headless:

```sh
python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/r01-manual-... \
  --headless --no-audio \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-calls-only --uni-first 0 --uni-last <frames-1> \
  --out /tmp/opencode/r01-arcade/<nombre>
```

Usa la UNI del líder del equipo grabado (por ejemplo `0004_0000.UNI` si el
líder es Ash); para calls-only solo hace falta que el archivo sea válido.

2. Trazar los cuatro pendientes y los controles:

```text
KOFXI_UNI_TRACE_CALLS=8c0a23fe,8c0a24c8,8c0a24ee,8c0a24f8,8c0a2424,8c0a242e,8c0a2060,8c0a377a,8c0c6338
```

3. Si aparece `0A23FE` (o cualquiera de los otros), capturar RAM+Ctx en esa
   llamada:

```text
KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT=1
KOFXI_UNI_TRACE_CALL_RETURN_CALLER=0x8c0a23fe
```

4. Comparar `SP+24`, `SP+132` y `u32[SP+132+1500]` con la rama conocida
   `0A2424/0A242E`.

## 7. Criterio de éxito

- Aparece una llamada desde `0A23FE`, `0A24C8`, `0A24EE` o `0A24F8` a
  `0A377A`/`0C6338`; **o**
- se captura `u32[actor+1500] != 0` con `SP+24 & 0x08000000` en el marco de
  `0A2060`.

Cualquiera de las dos desbloquea el fixture que falta para R01.

## 8. Si el grabador falla

- Comprueba que estás usando el build con ventana y el binario correcto.
- No uses `--headless`.
- Verifica la ROM (`make verify-rom`).
- Si el juego no arranca una partida, prueba a insertar moneda/Start otra vez;
  el modo Arcade necesita selección real, no el arranque built-in.
- Conserva el directorio y el `report.txt`; con eso puedo diagnosticar.
