# Piloto Fightcade → Flycast Dojo → recomp, 2026-11-06

> **Disponibilidad local posterior:** por petición explícita del usuario se
> vació `artifacts/` al finalizar el ensayo. Los archivos locales citados aquí
> ya no están disponibles; se conservan este informe, recetas y hashes, no los
> binarios ni capturas. Véase [inventario y limpieza](artifacts-cleanup-2026-11-06.md).
> Los resultados siguientes son evidencia histórica del ensayo, no una nueva
> ejecución ni una garantía de regeneración de todos sus artefactos.

## Alcance y resultado parcial

A petición del usuario se investiga **un** replay de KOF XI como posible corpus
natural para R04/EQ-01. Se obtuvo acceso al stream público y una cabecera Dojo
válida; **no** se ha demostrado descarga completa, reproducción determinista ni
comparación con el recomp. No cambia R01–R05 ni estados del inventario.
No se abrió el emulador ni se modificaron configuraciones o saves del usuario.

Fuente: <https://replay.fightcade.com/flycast/flycast_kofxi/1793711488331-3701>.

## Transporte y receta

`curl --silent --show-error --max-time 25 --dump-header - --output /dev/null URL`
devuelve HTTP 301 con:

```text
fcade://stream/flycast/flycast_kofxi/1793711488331-3701.2,7007
```

No es un enlace directo a un `.flyr`. El host del stream usado es
`ggpo.fightcade.com:7007`. El downloader de
[3sx](https://github.com/crowded-street/3sx/tree/main/tools/fcade-replays)
emplea el protocolo GGPO/FBNeo big-endian: no debe trasladarse sin adaptación.
Una prueba acotada con ese handshake recibió EOF; una petición Dojo con el
token entero como quark agotó el timeout de lectura.

La petición que sí obtiene datos reproduce `receiver_client_thread()` de
[Dojo 6.46](https://github.com/blueminder/flycast-dojo/blob/dojo-6.46/core/dojo/DojoSession.cpp):

1. Separar quark `1793711488331-3701` y spectate key `2`.
2. Serializar las cadenas quark, key y juego `kofxi`, cada una con longitud
   `uint32 little-endian` que incluye el NUL final.
3. Anteponer cabecera `<III`: tamaño del cuerpo, secuencia `1`, comando `4`
   (`SPECTATE_REQUEST`). Enviar por TCP y conservar los bytes recibidos.

No necesita consultar el catálogo HTTP ni copiar cookies del navegador.
La prueba anterior de catálogo encontró HTTP 403/Cloudflare; esto no implica
que los listados masivos sean accesibles.

Los límites de las capturas de este piloto son 30/180 segundos y 16/32 MiB,
respectivamente, con timeout de lectura. Un límite o timeout no equivale a EOF
ni acredita integridad. No reintentar masivamente ni sobrescribir capturas.

## Evidencia local y validación de formato

Artefactos privados/no versionados:
`artifacts/fightcade-pilot/1793711488331-3701/`.

- `1793711488331-3701.raw-stream.bin`: 521602 bytes; captura limitada a
  30,073 s, **no EOF**. SHA-256
  `2b3fc7af6bedc90ac47e8fd53516cddba1e3a0e7c8d27049a4ded556f3dfc78a`.
- `raw-download.json` y `prefix-analysis.json`: resumen de transporte y análisis.
- `1793711488331-3701.stream.flyr` / `download.json`: primer intento de lector
  enmarcado, detenido por límite de tamaño tras perder encuadre. El sufijo
  `.flyr` **no** significa archivo validado para reproducción.
- `1793711488331-3701.capture-180s.bin`: 3058914 bytes; detenida por límite
  de 180,008 s, **no EOF**. SHA-256
  `0f7a349cf574c2b7dc6dbb69b67a0f707a602b674d90d9c448c195eb7d0e1a4b`.
  `capture-180s.json` conserva también los bytes exactos de la petición;
  `capture-180s-analysis.json` registra el diagnóstico posterior.

La captura de 30 s comienza con `PLAYER_INFO` y `SPECTATE_START`: jugadores
`shingo_KOFXI` / `qhfqhf7`; versión 3; juego `kofxi`; quark correcto;
0 ejes analógicos; hash/commit de savestate vacíos en la cabecera.

El lector estricto reconoce un prefijo de 339010 bytes: 117 mensajes
`MAPLE_BUFFER`, 14040 registros de 24 bytes y 14039 IDs únicos (0–14038), con
ID 13920 duplicado. Observa también dos mensajes `PLAYER_WIN` de valor 1;
no bastan para afirmar el resultado final de la sesión.

En offset 339010 la cabecera esperada ya no tiene un comando reconocido:
`d73600000000000006020000`. El resto del stream contiene patrones de buffers,
pero no se debe resincronizar silenciosamente, deduplicar ni declarar completitud.
Falta determinar si se debe al archivo servido, al protocolo o a una suposición
del lector. No se atribuye todavía a un bug de Dojo/Fightcade.

La captura de 180 s reproduce exactamente el mismo punto de fallo de encuadre
y la misma cabecera inválida. Una búsqueda **diagnóstica, no un parser aceptado**
localiza cabeceras candidatas de buffers hasta secuencia 126601, además de
cabeceras repetidas dentro de lo que una cabecera anterior declara como cuerpo
(offsets 336114/336138, 339034/339082 y 341978/342050). Los gaps de 32 bytes
entre otros buffers incluyen mensajes de victoria y no se clasifican por sí
solos como corrupción. Ampliar la captura no resuelve el primer fallo.
No se exportaron inputs reparados ni se ejecutó esa captura en Dojo/recomp.

Para discriminar entre particularidad del archivo servido y una diferencia del
lector/protocolo, hace falta comprobar primero este enlace en un Dojo oficial
compatible y aislado. Si allí reproduce, contrastar su ruta de recepción/carga
con los bytes guardados; si también falla, conservarlo como caso de error y
seleccionar otro replay corto para el piloto de equivalencia.

## Estado inicial candidato

La selección por fecha del índice `commits` de
[flycast-netplay-savestates](https://github.com/blueminder/flycast-netplay-savestates)
da `4269410e3303f8b69d2a83cd5991dcc23fea38a2` como última entrada KOF XI
anterior al quark. Se descargó `kofxi.state.net` de ese commit, aislado en los
artefactos; no se instaló en el perfil del usuario.

- Tamaño: 4830440 bytes.
- SHA-256: `2359ee8d40663d0a20d6c2050bb664e2a5ce505e3c0101a313398f908a64c142`.
- MD5: `a7f0f956869b173930dc56a39d2a8156`.

Es un **candidato por el fallback temporal de Dojo**, no una identidad validada
contra este replay. Su cabecera no proporciona un hash para contrastarlo.
El Flycast instalado en `/Applications/Flycast.app` es upstream v2.6 según
`Info.plist`, no prueba de disponibilidad de Dojo compatible. El tag Dojo 6.46
publica un asset macOS; aún no se descargó ni ejecutó.

## Puertas pendientes

1. Explicar el encuadre y comprobar el fin real del replay sin perder inputs.
2. Reproducir en una instalación Dojo compatible y aislada con ROM original,
   BIOS y savestate identificados; repetir y comparar observables por frame.
3. Resolver estado inicial equivalente en recomp (no tiene importador completo
   de estados Dojo), mapeo de mandos y calendario de consumo de input.
4. Sólo entonces contrastar la primera divergencia y ampliar el corpus.

Este piloto no acepta equivalencia independiente, CPU/IRQ ni cierre de R04.

## Segundo replay corto: `1793804014826-6269`

El usuario aporta <https://replay.fightcade.com/flycast/flycast_kofxi/1793804014826-6269>
con duración indicada de 4:09 y solicita reproducirlo. La misma petición Dojo,
sustituyendo el quark, obtiene **EOF real** en 21,134 s:

- 359310 bytes; SHA-256
  `1443084540e7220fa93a1575c2e2f0fde782ef6f38c4c28ba8f66db82b19ee73`.
- 124 mensajes `MAPLE_BUFFER`, 14880 registros de 24 bytes.
- Se verificó `frame_ids == list(range(14880))`: IDs 0–14879 exactamente,
  sin huecos ni duplicados; todos los mensajes enmarcados hasta EOF.
- Cabecera v3, juego `kofxi`, jugadores `DIRG` / `shingo_KOFXI`; hash y commit
  del savestate vacíos. Cuatro mensajes `PLAYER_WIN` de valor 1, sin interpretar
  su posible duplicación como cuatro partidas.
- Duración de inputs ≈248 s a 60 Hz, compatible con la duración indicada;
  no confundir con la duración host de descarga.

Artefactos aislados en `artifacts/fightcade-pilot/1793804014826-6269/`:
`raw-stream.bin`, `download.json`, `analysis.json` y copia byte a byte
`kofxi__1793804014826-6269.flyr`. **Integridad de transporte/formato aceptada
para esta captura; reproducción y equivalencia siguen pendientes.** El segundo
replay demuestra que el fallo de encuadre del primero no se presenta siempre.

### Intentos de reproducción en macOS

Se descargó el asset oficial `macos-flycast-dojo-6.46.zip` (SHA-256
`c255b0986ea5ded77e367507582c6e67663ae5c62931a38546e26a7af15923b0`)
a `artifacts/fightcade-pilot/dojo646-macos/`. El ejecutable es x86_64 y corre
mediante Rosetta. No se instaló en `/Applications`.

El código macOS del tag admite `DOJO_BASE_DIR`: se usa el perfil nuevo
`1793804014826-6269/dojo-profile`, con ROM original renombrada `kofxi.zip`,
BIOS del usuario copiada, NVMEM distribuida por Dojo y el savestate candidato
ya identificado. Se reproducirá vía recepción nativa del mismo replay:

```text
[dojo]
Enable = yes
Receiving = yes
ActAsServer = no
SpectatorIP = ggpo.fightcade.com
SpectatorPort = 7007
Quark = 1793804014826-6269
SpectateKey = 2
```

Primer intento: se omitió `ActAsServer=no` (el default es `true`), por lo que
el proceso quedó escuchando en vez de solicitar el stream. SIGTERM no lo
cerró. Segundo intento, iniciado antes de terminar ese proceso: se creó un
perfil adicional `2/` por la detección de instancias de Dojo; no se usa como
prueba controlada. Su log identifica el juego pero registra `mprotect failed,
errno 13`. Se terminaron únicamente esos dos procesos creados por el piloto
(PIDs 95662/95844, SIGKILL); los resultados `returncode=-9` son interrupciones
del operador, no crashes espontáneos ni fin de replay.

Tercer intento: sin otras instancias del piloto, `ActAsServer=no` y
`Dynarec.Enabled=no` para evitar depender del JIT x86 bajo Rosetta. El log
confirma recepción de los jugadores, selección del mismo commit histórico y
carga de estado versión 814, 34030259 bytes descomprimidos. No se obtuvo combate
visible y se interrumpió el proceso propio (PID 95932, SIGKILL, 130,359 s).
No atribuir el atasco sólo al aviso `mprotect`: también aparece en el intento
arm64 que sí muestra reproducción. La causa exacta de los atascos x86 no se
ha aislado.

### Reproducción visible con Dojo 6.53 nativo arm64

Se descargó después el asset oficial compatible con Fightcade
`macos-arm64-flycast-dojo-6.53.zip`, SHA-256
`ecb6fd33f328e505353323eb34d4ee69869d3b82826498dca70ddfcdf91f7615`,
a `artifacts/fightcade-pilot/dojo653-macos-arm64/`. Se verificó arquitectura
Mach-O arm64 y soporte de `DOJO_BASE_DIR` en el código de ese tag.

Perfil independiente `dojo653-profile`, sin otras instancias del piloto,
`ActAsServer=no`, `Dynarec.Enabled=yes` y región Japón. El binario oficial
6.53 elige el mismo commit y carga el estado v814. La captura
`dojo653-playback-window.png` muestra selección de personajes, nombres
`DIRG` / `shingo_KOFXI` y contador de replay `874 / 12360` (el denominador es
lo recibido en ese instante, no la cantidad final validada del archivo).
La segunda captura `dojo653-combat-window.png` muestra combate con daño,
personajes activos Ralf/Ryo, reloj 86 y contador `3643 / 14880`.
Esto acredita **selección y combate reproducidos**, no partida completa,
determinismo ni equivalencia con recomp. El intento terminó a los **300,033 s**
por el límite de seguridad del wrapper, que cerró su proceso hijo; **no** fue
una salida natural ni un crash espontáneo. `dojo653-playback-result.json`
conserva ese resultado y `dojo653-playback.log` la carga/recepción. No se
capturó el frame final ni un resultado de partida que permita acreditar
reproducción completa. El tiempo host transcurrido, aunque supere la duración
nominal del replay, no sustituye esa evidencia.

Balance de este incremento: descarga íntegra y reproducción de selección/combate
demostradas para el replay corto en arm64. Pendientes: final observable, segunda
corrida con estado por frame para determinismo y alineación/importación de estado
en recomp. El ensayo no produjo todavía un corpus diferencial aceptado.

No se cambiaron protecciones de macOS, firmas ni configuración de la instalación
del usuario. El aviso `mprotect failed` también se observa en este binario;
por sí solo no demuestra un fallo fatal de JIT.
