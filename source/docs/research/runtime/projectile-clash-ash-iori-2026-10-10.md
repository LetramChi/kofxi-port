# Choque de proyectiles: Ash contra Iori (10 oct 2026)

## Resultado

**Contacto y neutralización confirmados para este par y este timing.** La
repetición instrumentada registra dos contactos recíprocos entre los proyectiles
en fight frame 88. En la captura siguiente, Ash desactiva las cajas de su
proyectil e Iori elimina el suyo de la tabla de objetos. La vida permanece
112/112. Los controles individuales sí alcanzan al rival y reducen su vida.
Las reglas generales de prioridad y resistencia de otros proyectiles siguen
pendientes.

La investigación no cambia bytes de `0004_0000.UNI` ni asigna una interpretación
nueva a sus campos. Vincula una observación de runtime con Ash `actionID 188`,
Ventose LP ya identificado, y con Iori `actionID 191`, cuyo nombre sigue sin
confirmar. Los `.UNI` de la webapp son datos de animación; esta colisión incluye
entidades temporales creadas durante la pelea y requiere evidencia de runtime.

## Primera serie: controles visuales y de vida

Las tres partidas usan el mismo escenario Ash P1 contra Iori P2, con los mismos
personajes suplentes. En el ensayo simultáneo, P1 lanzó carga atrás → adelante
LP y P2 el movimiento registrado como actionID 191. El logger observó Ash 188
desde fight frame 72 e Iori 191 desde frame 77. Ambos empezaron con 112 de
vida y terminaron la ventana de 180 frames con 112.

| Caso | Evidencia runtime | Resultado |
|---|---|---|
| Ambos ataques | `artifacts/versus/20261010T151707.423054Z` | Ash 188 + Iori 191; vida 112/112 durante los 180 frames. En `capture-95-possible-clash.bin` se ve el efecto verde entre ambos. |
| Ash sin respuesta | `artifacts/versus/20261010T151801.809335Z` | Ash 188; Iori pierde vida 112→103 en fight frame 104. |
| Iori sin respuesta | `artifacts/versus/20261010T151600.815810Z` | Iori 191; Ash pierde vida 112→101 en fight frame 39. |

Los dos controles muestran que cada acción sí puede alcanzar y dañar al otro
personaje por separado. Al lanzarlas juntas no hay pérdida de vida. Eso descarta
que ambas acciones sean inocuas, pero por sí solo no distingue choque de
proyectiles de una interacción de prioridad, invulnerabilidad o timing.

## Inspección de objetos temporales y capturas

El dump RAM guarda una tabla de objetos que empieza en `0x8C217FD0`. Además de
los seis luchadores aparecen objetos transitorios durante los disparos:

- En fight frame 85, el objeto de tabla 6 tiene descriptor `0x0400`, empieza en
  x=608 y está asociado con el lado de Ash. En fight frame 95 está en x=788 y
  conserva bytes de caja `00 00 38 00 2D 00 26 0A 10 FF`, **inactiva** según
  la máscara de slots. La primera lectura confundió conservación de bytes con
  activación; esta interpretación queda corregida.
- El objeto de tabla 7, descriptor `0x1005`, aparece durante la acción de Iori.
  Su posición registrada permanece en x=928 en las capturas disponibles y no
  expone una caja activa en ese layout. La captura instrumentada identifica
  además otro objeto `0x0405`: ese es el proyectil que recibe el contacto.
  El `0x1005` queda como efecto auxiliar, no como el proyectil de esta prueba.
- A fight frame 95, los personajes siguen en x=608 y x=928, ambos con 112 de
  vida. La captura visual muestra el efecto verde de Ash en el espacio entre
  ellos. En fight frame 110 la vida sigue intacta y el efecto ya no es visible,
  aunque los datos del objeto Ash aún conservan bytes de cajas inactivas.

La primera serie no contenía el instante preciso del contacto. La repetición
siguiente resuelve esa limitación.

## Segunda serie: callback, resultado encolado y desactivación

Se reutilizó la sonda de contacto existente, sin recompilar ni cambiar el
binario (`92421b53acdb71424f00cf8aa483083db7a62263ba5d46bbbd8dc1d46fddec6c`).
Los tres escenarios conservan las mismas posiciones y el mismo timing de input;
cada control omite solamente el ataque del otro jugador.

| Caso instrumentado | Contactos aceptados | Vida final |
|---|---|---|
| `projectile-clash-contact-repeat-20261010` | Dos pares recíprocos en +88, entre cajas tipo `0x10` | 112/112 |
| `projectile-control-ash-contact-20261010` | Ataque Ash → cuerpo Iori en +102; vida aplicada en +103 y muestreada en +104 | 112/103 |
| `projectile-control-iori-contact-20261010` | Ataque Iori → cuerpo Ash en +108; vida aplicada y muestreada en +109 | 100/112 |

Los dos controles nuevos usan exactamente el timing del choque. El control
anterior de Iori disparaba 70 frames antes y daba -11; el control alineado da
-12. Son medidas de esas condiciones y receptores, no daño base universal.

En +87 la tabla contiene simultáneamente:

| Objeto | Descriptor | Char | Posición | Slot que se cruza | Máscara activa |
|---|---|---|---|---|---|
| `0x8C1A3B18` | `0x0400` | Ash, 0 | (748, 672) | 1, caja `0x8C1A3E36` | `0x03` |
| `0x8C1A412C` | `0x0405` | Iori, 31 | (832, 672) | 2, caja `0x8C1A4454` | `0x05` |

El callback `0x8C0B476C` recibe esos pares en +86, +87 y +88. El resultado
se encola en `0x8C0B4D10` dentro de `uni_record_contact_pair` en +88, primero
Ash→Iori y luego Iori→Ash. Las cajas antes de los flags de facing son:

- Ash: `00 00 38 00 10 00 3F 10 1E FF`.
- Iori: `00 00 1C 00 10 00 3F 14 1C FF`.

En +89, Ash cambia el actionID **del proyectil** de 0 a 1 y su máscara activa
pasa de `0x03` a 0; Iori `0x8C1A412C` deja de figurar en la tabla. El cambio de
Ash está registrado como `action_write` y se comprueba en RAM. La eliminación
de Iori se comprueba comparando los dumps +87/+89. Esto confirma contacto y
neutralización, además de la ausencia de daño a personajes.

**Tipo de caja:** ambas cajas que chocan tienen ID `0x10`, etiquetado
`projVuln` por el mapa heredado de PS2. No son las cajas `clash` `0x80..0x83`
de ese mapa. La prueba confirma el uso de `0x10` en esta interacción Atomiswave;
no demuestra una clasificación exhaustiva del resto de los IDs.

## Enlace con los bytes UNI

La geometría cruda correspondiente existe en los UNI originales:

| Personaje | Bytes | Offset Sec10 / archivo | Animaciones del directorio |
|---|---|---|---|
| Ash | `3F 10 1C 00 1E 10` | 21600 / 36160 | 137 |
| Iori | `3F 10 0E 00 1C 14` | 22924 / 35212 | 149 |
| Iori, variante | mismos bytes | 23060 / 35348 | 150 |

El patrón de Ash también se repite en Sec10+29794 (aliases 166..168). Son
coincidencias exactas de geometría y estructura; esta traza no contiene lecturas
UNI atribuibles al decoder para demostrar el enlace instrucción por instrucción.
El parser de entonces descartaba el bloque Ash 137 por sus frame words con nibble
alto 6 (`0x6178` al inicio); `_is_anim_record_start` aceptaba solamente 0/1.

> **Actualizado 2026-10-19:** ese filtro era erróneo. El `u16`+16 del registro
> no tiene 12 bits de `frame_id`: son **10 bits** + 2 de flags (10–11) + índice
> de tabla primaria (12–15), y la frontera de registro la da el consumo
> determinista del `uni_decode_animation`, no una firma. El parser ya no usa
> `_is_anim_record_start`; ver
> [`sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](../animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).

## Relación con los datos UNI y webapp

- Ash `actionID 188` ya está etiquetado como Ventose LP en
  `docs/research/runtime/ash-frame-data.md` y en el override de Ash de
  `webapp/kofxi_web/etl/extractors.py`.
- No se añade una etiqueta genérica para Iori 191: los overrides son por
  personaje y esa acción no ha sido identificada por nombre.
- El servicio de investigación de la webapp presenta el contacto confirmado para Ash
  e Iori junto con sus límites, controles y siguiente comprobación. Es evidencia
  de runtime adjunta al conocimiento UNI, no un cambio en el archivo UNI.
- El playground todavía compara cajas de personaje; no modela entidades de
  proyectil ni reproduce esta interacción.

## Reproducción y trabajo pendiente

Los escenarios están versionados en `recomp/scenarios/projectile-*.toml`.
Ejecutar cada uno con `scripts/run_recomp_versus.py --headless --uni-probe
rom_samples/personajes/0004_0000.UNI --uni-first 65 --uni-last 125`. Para el
choque se añadió una repetición con capturas +87/+88/+89, necesaria para
vincular los punteros a objetos vivos antes de que se retire Iori.

```sh
python3 scripts/analyze_recomp_projectile_clash.py \
  artifacts/versus/projectile-clash-contact-repeat-20261010 \
  artifacts/versus/projectile-control-ash-contact-20261010 \
  artifacts/versus/projectile-control-iori-contact-20261010 \
  --out docs/research/runtime/projectile-clash-ash-iori-2026-10-10.json
```

El informe conserva hashes del binario, trazas, capturas y UNI. El analizador
exige partidas completas de 180 frames, mismo binario, dos pares recíprocos,
objetos vivos Ash/Iori, desactivación posterior y daño en ambos controles.
Quedan por aislar prioridad/resistencia de otras variantes, el consumidor que
retira el proyectil Iori y el formato de registros de efectos Ash con nibble 6.

## Archivos fuente de evidencia

Los artefactos capturados están bajo `artifacts/versus/` con los nombres de
carpeta indicados en la tabla. Cada uno conserva escenario, eventos por frame,
capturas RAM/VRAM y reporte del mismo binario de recompilación. Las imágenes de
frame 95 y 110 usadas durante el análisis estaban en `/tmp` y no forman parte
del registro persistente.
