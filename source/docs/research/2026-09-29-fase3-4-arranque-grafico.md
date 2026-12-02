# DreamRecomp: reanudación de tareas y primeros gráficos de KOF XI

Fecha: 2026-09-29. Base: `ac79874` (fase 2), precedido por `9e59239`
(cartucho/G1), `d463f5d` (plan/spike), `232df7c` (integración).
**[M]** = medido aquí; **[L]** = lectura de código; **[P]** = pendiente.

## Resultado

**[M] El ejecutable recompilado alcanza título, selección de personajes y una pelea
(Ash contra King), con captura visual de cada fase.** Se eliminan los dos bloqueos de la fase 2: el salto a
`0xffffffff` durante el arranque traducido y la espera gráfica sin renders.
No equivale todavía a certificar un port completo: el audio de las corridas
nuevas es silencioso y una corrida de 60 s todavía usa fallback al intérprete.

Los cambios son parches sobre copias de build; el submódulo permanece intacto.
Las capturas y reportes están en `artifacts/recomp/2026-09-29-bringup/`
(ignorados por git; contienen datos derivados del juego).

## 1. Fallo de reanudación en el emisor

**[M] Antes:** con flash persistente, ejecución traducida falla a 0,308 s,
frame 17, PC `0xffffffff`. Con flash nueva la nota de fase 2 medía 0,29 s.

**[L] Causa identificada:** cada función generada tiene un cuerpo `__resume`
que recibe un PC interior. Antes de despachar ese PC, consulta interrupciones.
Ese punto guardaba siempre `spec_.entry` en `c.pc`, incluso al reanudar en
medio de una función. Si el manejador cambia de tarea, guarda un SPC que
apunta al prólogo, aunque el estado de registros/pila pertenece a la
continuación. La tarea puede volver a ejecutar el prólogo con la pila ya
modificada.

`0006-emitter-resume-poll-pc.patch` cambia únicamente ese PC de consulta a
`resume_pc ? resume_pc : spec_.entry`. No altera el SH-4 del juego ni sustituye
sus funciones por implementaciones manuales.

**[M] Regresión sintética:** un pequeño programa SH-4 se traduce y compila en
el build. Se reanuda después de un prólogo que modifica la pila, con una
interrupción pendiente; la prueba exige que el PC guardado sea la continuación,
y que al retomarla el prólogo no vuelva a ejecutarse. Al retirar la corrección
solo del fixture generado, la prueba falla (guarda `0x8C010000` en vez de
`0x8C010008`); al restaurarla pasa. El caso no contiene ROM.

## 2. La espera gráfica era una traducción de store queues ausente

**[M] Antes:** 3 s interpretados, 179 frames, 3 chunks TA, 2 list-init,
0 renders, PC final `0x8C028684`. Los tres chunks son ceros y se interpretan
como fin de lista opaca. El DMA consume RAM todavía vacía.

**[M] Instrumentación temporal:** un `pref` con dirección `0xE000F040`
se enviaba a `0x0000F040`, porque QACR valía cero. Esto también explica
las escrituras anchas de ceros a la flash observadas en la fase 2.

**[L] DreamRecomp ignoraba la MMU:** `sq_flush()` solo calculaba el destino
con QACR; el launcher mapeaba `0xF0000000..0xF8000000` a `NullRegion`,
incluyendo los arrays UTLB. KOF XI sí programa esos arrays, por ejemplo desde
`0x8C04F508`, y habilita MMUCR.AT. La investigación anterior ya había medido
con Flycast una entrada que traduce `0xE1000000` a `0x10000000` (TA), ver
[frontera gráfica](2026-09-28-gfx-question.md#emisión-de-parámetros-ta-por-la-plataforma-2026-09-28).

**[M] Control exploratorio:** forzar QACR a `0x0C` permitió 138 renders/3 s.
Eso demuestra la relevancia del destino de las escrituras, pero no reproduce
el mapeo TA ni la MMU. **Ese ajuste se retiró; no forma parte de la solución.**

`0005-sq-utlb-translation.patch` implementa:

- 64 entradas UTLB, accesibles por los arrays de dirección y datos;
- sincronización de los bits V/D entre ambos arrays;
- traducción de store queues con MMUCR.AT activo, tamaños de página
  1 KiB/4 KiB/64 KiB/1 MiB, ASID y páginas compartidas;
- invalidación por MMUCR.TI; QACR conserva su comportamiento con AT desactivado;
- error explícito ante miss/múltiples matches o escritura asociativa no soportada.

**Límite:** es soporte para las store queues del kernel de este juego, no una
MMU general. No implementa LDTLB, excepciones TLB del guest ni comprobación
completa de privilegios/permisos; el tratamiento de SV supone ejecución
privilegiada. No usar esta integración como prueba de conformidad SH-4.

Las pruebas sintéticas cubren QACR/AT, los cuatro tamaños, ASID, segunda cola,
invalidación, bits V/D y detección de matches duplicados.

## 3. Mediciones tras ambos parches

Host aarch64; `--rtc-seed 1 --no-audio`; saves independientes en `/tmp`.
El modo headless cuenta/procesa listas y eventos, pero no rasteriza cada frame.

| Corrida [M] | Frames | Renders / terminados | Sin traducir | Accesos sin mapear |
|---|---:|---:|---:|---:|
| Intérprete, 3 s, flash existente | 179 | 138 / 138 | 0 | 0 |
| Traducido, 3 s, flash nueva | 179 | 137 / 137 | 0 | 0 |
| Traducido, 60 s, moneda/Start | 3596 | 3439 / 3439 | 3345 | 0 |
| Traducido, 45 s, botones demasiado tempranos | 2697 | 2655 / 2654 | 0 | 0 |
| Traducido, 75 s, secuencia de selección | 4495 | 4246 / 4246 | 9937 | 0 |

La diferencia de un render pendiente al límite de tiempo no significa fallo:
la ejecución termina mientras el evento de fin de render está programado.

La corrida de 60 s tarda 80,66 s de host (0,7×), genera 1 328 115 chunks TA y
registra una moneda. Los fallbacks son `0x8C064704` (2047), `0x8C064710` (631),
`0x8C064724` (631), `0x8C0A9D9C` (36). Los tres primeros corresponden a bloques
interiores de código SH-4; el cuarto continúa excluido por el cuelgue previo
del emisor. **No se eliminó `DREAM_DEV_INTERPRETER`.**

**[M] Audio:** ARM7 ejecuta instrucciones y atiende interrupciones; la corrida
larga produce 2 646 088 muestras, todas cero, y el mezclador cuenta cero
key-ons. `--no-audio` desactiva la reproducción al host, no estas métricas.
No se afirma que el sonido funcione. La corrida interpretada anterior al
arreglo sí tenía muestras no nulas, por lo que conviene comparar de nuevo
ambos motores después del arreglo antes de atribuir la causa.

## 4. Evidencia visual sin ventana

Se agregó `kofxi_render_capture`, que usa el renderer Vulkan de DreamRecomp
con un contexto offscreen. Consume una lista TA y su VRAM/registros del mismo
instante. Permite comprobar los píxeles aunque no haya acceso a `/dev/dri`.

**[M] Lavapipe/llvmpipe** funciona en este entorno:

- Frame 1200 de la corrida de 60 s: selección de personajes, Ash, retratos,
  `timecount 17`; 91 polígonos, 364 vértices, 6 texturas, cero fallos de textura.
- Frame 2400 de la corrida de 45 s: logo/título con `CREDITS 1`; 184 polígonos,
  736 vértices, 181 texturas, cero fallos de textura. Start en frame 360 fue
  demasiado temprano para entrar en selección en esa corrida.

- Frame 4200 de una corrida de 75 s: **pelea de Stage 01, Ash contra King**,
  barras de vida, escenario y temporizador 97; 143 polígonos, 644 vértices,
  31 texturas, cero fallos de textura. Archivo local `fight.png`.

La última corrida tarda 95,67 s de host (0,8×), termina por límite de tiempo,
no por fallo, y procesa 1 671 136 chunks TA. Sigue sin audio (3 307 609 muestras
cero, cero key-ons). No se certifica todavía una pelea completa, fin de ronda,
entrada manual en ventana o exactitud visual píxel a píxel contra Flycast.
La selección con el guion llegó a combate; no se aisló cuál botón concreto
confirmó cada personaje ni qué selecciones resolvió el temporizador.

## 5. Reproducir

Desde la raíz del repo, con las ROM `.dec` ya disponibles:

```sh
python3 recomp/scripts/extract_payload.py
cmake -S recomp -B build/recomp -DDREAM_DEV_INTERPRETER=ON -DDREAM_WERROR=OFF
cmake --build build/recomp --target kofxi_boot kofxi_devices_tests kofxi_resume_tests kofxi_render_capture --parallel 8
ctest --test-dir build/recomp -R kofxi --output-on-failure
mkdir -p /tmp/kofxi-check/save
KOFXI_SAVE_DIR=/tmp/kofxi-check/save build/recomp/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --max-seconds 60 \
  --press coin@600,start@660,lp@750,lp@780,lp@810 \
  --dump-ta /tmp/kofxi-check/select.bin --dump-ta-at-frame 1200 \
  --dump-vram /tmp/kofxi-check/end.vram --report /tmp/kofxi-check/report.txt
build/recomp/kofxi_render_capture /tmp/kofxi-check/select.bin /tmp/kofxi-check/select.ppm
```

Si ccache intenta escribir fuera de una sandbox, usar un directorio escribible:
`CCACHE_DIR=/tmp/kofxi-ccache cmake --build ...`.
Para forzar renderizado por CPU en este host:
`VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.aarch64.json`.
La ruta del ICD cambia según arquitectura/distribución; no va embebida en código.
`kofxi_render_capture` solo se crea si existe el target Vulkan upstream.

Para reproducir la llegada a pelea, usar flash nueva y sustituir las opciones
correspondientes del comando de captura por:

```sh
--max-seconds 75 \
--press coin@600,start@660,lp@1200,hp@1320,blowback@1440,lk@1560,hk@1680,lp@1800,hp@1920,blowback@2040,lk@2160,hk@2280 \
--dump-ta-at-frame 4200
```

Para probarlo interactivamente en una sesión gráfica, añadir `--window` al
launcher. Las teclas upstream son flechas, Z/X/A/S y Enter; la moneda puede
inyectarse con `--press coin@600` (no hay tecla de moneda integrada todavía).
No se verificó ventana en esta sandbox: la evidencia visual procede del
mismo renderer en modo offscreen.

## 6. Siguiente trabajo

1. Validar una pelea completa, fin de ronda, transiciones y controles manuales
   en ventana. La llegada a pelea ya tiene evidencia visual.
2. Comparar audio traducido/interpretado y revisar las órdenes al ARM7/AICA.
3. Resolver la función excluida `0x8C0A9D9C` y cubrir los bloques `0x8C0647xx`.
4. Cerrar la cobertura dinámica antes de intentar una compilación sin intérprete.

## 7. Validación de código

**[M]** 45 casos de dispositivos/SQ, 1 caso de reanudación con código generado y
72 casos del runtime upstream: 118 casos pasan (3 targets CTest). El submódulo
no tiene modificaciones. La generación del fixture se hace en el build, sin
ningún byte de ROM. La herramienta offscreen comprueba tamaños y errores de
lectura/escritura de las capturas.

## Actualización 2026-09-30: audio y rendimiento

`recomp/patches/0010-aica-32bit-keyon.patch` corrige el disparo del mezclador
cuando el ARM7 escribe `KYONEX` con una operación de 32 bits: antes solo se
aceptaban escrituras de 8 o 16 bits. La corrida del mismo guion llegó a la pelea,
registró 68 key-ons, 8 canales activos y 2 803 916 muestras no nulas de
3 307 609.

El código SH-4 generado para KOF XI ahora se compila con `-O3` (se conserva el
resto de opciones estrictas de punto flotante). Esa corrida procesó 4 495 frames
en 76,03 s de host para 75 s de guest: 1,0×. El reporte quedó en
`/tmp/kofxi-fullspeed-o3/report.txt`. Sigue habiendo fallbacks al intérprete;
esta medición demuestra tiempo real para este guion y este host, no cobertura
completa ni rendimiento idéntico en otras máquinas.

La prueba interactiva del usuario midió 0,7× con ventana en un Mac M2 Pro,
pese a la mejora headless. Su captura reportó 7 902 texturas invalidadas por
cambios del guest en VRAM. `0007` esperaba a `vkDeviceWaitIdle` cada vez; esa
espera era redundante porque `Offscreen::render` ya espera el fence antes de
devolver el control al guest. Se quitó la espera global al retirar esas
texturas. Falta repetir `make recomp-play` en el Mac para medir el efecto en
ventana.

## Actualización 2026-09-30: perfiles de gameplay

La segunda corrida interactiva del usuario quedó en 0,6× (103,7 s de guest en
181,9 s de host). Los destinos sin traducir más activos fueron
`0x8c0744e0` (8 430 llamadas) y el grupo `0x8c0645xx` (hasta 4 087 llamadas).
Se añadieron esos 12 destinos a `functions.extra`; el reporte local de 20 s
ahora llega a `untranslated call targets: 0` y procesa 20 s de guest en 21,7 s
de host. La sesión completa con ventana aún necesita medirse en el Mac.

También se retiraron las esperas globales de GPU de las rutas de invalidación
de texturas: el render offscreen espera su fence antes de volver al guest. El
parche `0011` conserva en caché las texturas de color directo al cambiar la
paleta y vuelve a retirar las texturas indexadas, que sí dependen de ella.

La siguiente corrida del usuario siguió a 0,7× (39,5 s de guest en 56,7 s de
host), así que esas optimizaciones no resolvieron el límite de velocidad. Sí
bajaron las invalidaciones por paleta de 327 a 19, y las texturas decodificadas
de 179 952 a 36 974. El único destino sin traducir fue el excluido
`0x8c0a9d9c` (352 llamadas), demasiado poco frecuente para explicar por sí
solo esa diferencia. `0012` agrega promedios de tiempo por render, preparación
de texturas, espera del fence de GPU y presentación para localizar el coste en
la próxima captura.
