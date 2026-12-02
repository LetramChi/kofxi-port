# Replays Fightcade: descarga, reproducción y comparación

Entrada: `scripts/fightcade_replays.py`, Python **3.11+**, biblioteca estándar.
[Contrato y tareas](../../openspec/changes/build-fightcade-replay-harness/proposal.md).

**Estado:** descarga/validación, perfiles Dojo, transporte local, selección de
muestra y comparador implementados. Ejecución real comprobada en macOS arm64
con Dojo 6.53. No hay todavía adaptador de captura guest/final ni estado inicial
equivalente demostrado con recomp: **la paridad real continúa BLOCKED**.
No se pretende que reproducir el vídeo demuestre igualdad por frame.

## Límites y almacenamiento

Por defecto se usa `artifacts/fightcade/`, con marker propio, presupuesto de
512 MiB, 32 MiB por replay, 4 MiB por mensaje y 120 s por descarga. Logs del
emulador: máximo 8 MiB. No se generan snapshots de RAM/VRAM ni audio grabado.
No se adopta una carpeta ajena/no vacía, se rechazan symlinks en el workspace,
no se sobrescribe evidencia ni se borran archivos para hacer sitio.

El presupuesto se comprueba antes de adquirir/copiar recursos y se monitoriza
durante la ejecución. **No es una cuota del SO**: un emulador externo puede
escribir más entre comprobaciones; el monitor detiene sólo su proceso hijo al
detectarlo. Los recursos externos al workspace no se cuentan. Las copias de
ROM/BIOS/estado sí; con el ROM original cada perfil necesita unos 240 MB. Para
repetir sin exceder 512 MiB, exportar informes compactos y limpiar explícitamente
el workspace o usar otro presupuesto aprobado; no almacenar cinco perfiles
grandes a la vez. Una captura fallida queda `.partial` y no se reutiliza como
replay completo.

Los argumentos globales van **antes** del subcomando:

```sh
python3 scripts/fightcade_replays.py --workspace /ruta/cache --budget-mib 512 download ID
```

## Descargar y validar

```sh
python3 scripts/fightcade_replays.py download \
  https://replay.fightcade.com/flycast/flycast_kofxi/1793804014826-6269

python3 scripts/fightcade_replays.py validate \
  artifacts/fightcade/replays/1793804014826-6269/replay.flyr \
  --quark 1793804014826-6269
```

Sólo se admite KOF XI/Flycast. La resolución HTTP **no abre** el manejador
`fcade://` del usuario y no sigue redirects arbitrarios. Si HTTP devuelve
403/Cloudflare, se detiene: no usa cookies ni intenta eludir ese control.
Si ya se dispone del redirect público (por ejemplo, cabecera `Location` al
abrir legítimamente el enlace), se puede aportar explícitamente:

```sh
python3 scripts/fightcade_replays.py download 1793804014826-6269 \
  --redirect 'fcade://stream/flycast/flycast_kofxi/1793804014826-6269.2,7007' \
  --timeout 60
```

Se comprueba que redirect/quark/juego/puerto coinciden; el host TCP está fijado
a `ggpo.fightcade.com:7007`. El protocolo se implementa desde Dojo, no desde
el downloader de FBNeo. `download.json` registra petición, EOF, hashes,
jugadores, conteo e integridad. `validate` offline no puede demostrar que el
servidor cerró la sesión: declara terminación UNKNOWN.

Parser soportado: cabecera v3, KOF XI digital sin ejes, mensajes 3/5/6/7 y
registros Maple de 24 bytes. IDs exactamente `0..N-1`. El primer buffer puede
usar secuencia 0; después usa frame inicial + 1. Cualquier versión, formato,
cadena, cuerpo, secuencia o identidad incompatible falla sin resincronizar.
Los mensajes de victoria se registran, **no se interpretan como número de
partidas**, pues se observaron duplicados. No se reparan entradas.

## Preparar recursos explícitos

El script no instala emuladores ni descarga ROMs/BIOS/estados. Proporcionar:

- Binario oficial **Dojo 6.53**, preferentemente de arquitectura nativa.
  Upstream Flycast no sustituye a Dojo para este replay.
- ROM original y BIOS obtenidos por el usuario. `prepare` ejecuta el verificador
  canónico de los ocho chips, no acepta el mod bilinear.
- Savestate y commit elegidos para la sesión. En el piloto el fallback temporal
  de Dojo eligió `4269410e3303f8b69d2a83cd5991dcc23fea38a2`; eso no autoriza
  aplicar el mismo estado a cualquier replay. Si la cabecera aporta commit/MD5,
  tienen que coincidir. Sin cabecera, la elección explícita debe justificarse.

Referencias del piloto (hashes públicos, archivos **no versionados**):

| Recurso | SHA-256 |
|---|---|
| ZIP oficial `macos-arm64-flycast-dojo-6.53.zip` | `ecb6fd33f328e505353323eb34d4ee69869d3b82826498dca70ddfcdf91f7615` |
| `kofxi.state.net` de ese commit | `2359ee8d40663d0a20d6c2050bb664e2a5ce505e3c0101a313398f908a64c142` |

El emulador oficial se obtiene de los releases de `blueminder/flycast-dojo`;
el estado de `blueminder/flycast-netplay-savestates` en el commit indicado.
No modificar firmas, cuarentena ni protecciones del equipo para ejecutarlo.

```sh
python3 scripts/fightcade_replays.py prepare 1793804014826-6269 \
  --dojo '/ruta/Flycast Dojo.app/Contents/MacOS/Flycast Dojo' \
  --dojo-version 6.53 --rom /ruta/kofxi_original.zip --bios /ruta/awbios.zip \
  --state /ruta/kofxi.state.net \
  --state-commit 4269410e3303f8b69d2a83cd5991dcc23fea38a2 --label run1

python3 scripts/fightcade_replays.py run \
  artifacts/fightcade/runs/1793804014826-6269-run1/session.json --timeout 300
```

`prepare` sólo copia y registra, sin ejecutar. Se crea un perfil nuevo, recursos
con hashes, NVMEM del bundle si está disponible y un índice de estados local
que fija la elección explícita. `run` revalida recursos y binario, aísla
`DOJO_BASE_DIR`/HOME y sirve **la captura local por loopback** (127.0.0.1,
puerto efímero). No vuelve a contactar Fightcade por cada reproducción.
No debe haber otra instancia de Dojo abierta: su mecanismo de múltiples
instancias puede añadir un subdirectorio `2/` e invalidar la preparación.

El flujo Python no tiene rutas personales. `run` está habilitado sólo en
macOS; devuelve **UNSUPPORTED** en Windows/Linux hasta verificar sus estrategias
de aislamiento y recursos. Descarga/validación/muestreo/comparación no dependen
del SO, pero sólo se han ejecutado aquí en macOS. No se afirma una matriz de
plataformas comprobada sin pruebas en cada una.

**Resultado actual intencional:** `run.json` distingue transporte enviado,
salida natural y timeout; `playback_complete=false`, estado INCOMPLETE y paridad
BLOCKED. Aunque el proceso salga con 0, no existe un marcador guest fiable del
último frame. El código de Dojo 6.53 sólo activa Lua si `NOT APPLE AND LUA_FOUND`;
se necesita otro adaptador o propuesta de compilación instrumentada para macOS.
No se ha editado ningún runtime de terceros para esquivar esa dependencia.

## Muestra pequeña reproducible

```sh
python3 scripts/fightcade_replays.py sample \
  docs/recomp/fightcade-replay-candidates.json --count 5 --seed 1 \
  --max-duration 300 --include 1793804014826-6269
```

El manifiesto versionado contiene **un solo candidato corto confirmado**;
actualmente devuelve INSUFFICIENT y exit 1. Faltan cuatro enlaces legítimos con
duración conocida. El selector no hace scraping ni inventa IDs; usa un orden
SHA-256 de seed/ID estable entre versiones de Python, elimina IDs repetidos y
registra filtros. Una muestra READY sólo significa lista seleccionada, no
replays descargados, cobertura de roster ni paridad.

Primero aceptar un caso completo y determinista en Dojo. Después capturar los
cinco, registrar personajes/mecánicas observados y extender por cobertura, no
por rating o cantidad. Conservar siempre los casos divergentes.

## Contrato del comparador

`compare reference.jsonl candidate.jsonl` requiere trazas de adaptadores
independientes. **No** acepta los logs de arranque ni convierte snapshots en
savestates. Una línea por objeto JSON, con este orden:

1. `kind=identity`: `identity` con SHA-256 de `rom_sha256`, `bios_sha256`,
   `initial_state_sha256`, `rtc_state_sha256`, `input_sha256` y
   `input_poll_schedule_sha256`; `domain`, `fields`, `anchor`,
   `expected_frames`, `initial_state_verified=true`,
   `input_alignment_verified=true`.
2. Frames `kind=frame`, `frame=0..N-1`, `inputs=[p1,p2]` de 16 bits
   efectivamente consumidos, `state` con todos los campos del dominio.
3. Exactamente `{"kind":"end","last_frame":N-1,"frames":N,"complete":true}`.

Dominio `gameplay-v1`: `scene`, `teams`, `actors`, `clock`, `rng` obligatorios;
los mappings, unidades y fase guest tienen que estar acreditados por el
adaptador. El dominio `synthetic-v1` (`scene`, `health`) sirve únicamente para
las pruebas del comparador, **no** para aceptar gameplay real. El resto es
BLOCKED. CPU/FPU/IRQ/PVR/audio quedan fuera de estos dominios.

Los hashes de status/RTC/polls deben describir una representación canónica
realmente comparable, no comparar a ciegas el archivo savestate de Dojo contra
un archivo de RAM de recomp. El CLI comprueba estructura e igualdad de la
evidencia aportada; **no puede certificar que un adaptador diga la verdad**.
Las banderas verificadas no deben escribirse manualmente para conseguir PASS.
Registrar versiones/mappings del adaptador y pruebas en el informe del lote.

Campos ausentes, final sin verificar, inicio/inputs incompatibles: BLOCKED o
INCOMPLETE. Primer observable diferente: DIVERGED con frame y valores. PASS
sólo para las secuencias completas del dominio declarado, sin realineación
temporal silenciosa. Valores `true` y `1` no se consideran equivalentes.
Límite de lectura: 32 MiB por traza; no se aceptan NaN/Infinity.

## Limpieza y pruebas

```sh
# Irreversible, sólo el espacio marcado del arnés; conservar antes informes necesarios.
python3 scripts/fightcade_replays.py --workspace artifacts/fightcade clean --yes

python3 -m unittest discover -s tests -p test_fightcade_replays.py -v
```

`clean` conserva sólo el marker. No usarlo sobre ROMs, saves o directorios
ajenos; el script rechaza espacios sin marker compatible/symlinks. Pruebas con
mensajes sintéticos, sockets locales, trazas inventadas explícitamente y
emulador falso, sin ROM ni Fightcade. Un PASS de esas pruebas demuestra el
arnés, no que recomp se comporte igual que Fightcade.

Exit codes: 0 para adquisición/formato/prepare/lista READY/compare PASS/clean;
1 para INCOMPLETE, INSUFFICIENT, BLOCKED o DIVERGED; 2 para errores/UNSUPPORTED.
