# Primer recorrido UNI observado en el recomp

## Pregunta y resultado

¿Podemos conectar una acción con sus bytes UNI, identificar los consumidores
originales y recuperar funciones C de esa ruta?

**Sí para el primer tramo:** Ash `actionID 88 → Sec4[60] → A001(anim80) →
Sec10 anim80 → Sec11 descriptores 174..179`. Se recuperaron cuatro funciones
en C99, verificadas contra el SH-4 original. Se observó una segunda acción de
Ash y consumo de UNI de Kim. El intérprete completo de Sec4, el decodificador
de Sec10 y el camino completo de daño todavía requieren decompilación.

## Receta y artefactos

Capturas locales, separadas de los saves de juego:

| Corrida | Resultado |
|---|---|
| `artifacts/uni-decomp/ash-normal/run01` | Ventana temprana y selección insuficientes; cero secciones de Ash identificadas. Control de cobertura, no prueba de ausencia de lectores |
| `ash-normal/run02` | Cinco secciones coinciden completas; 104.614 lecturas; acción 88 observada. PC de contexto, sin PC exacto |
| `ash-normal/run03` | PCs exactos en consumidores instrumentados; 105.483 lecturas; Ash 88 y 95 |
| `ash-normal/run04` | Repetición de run03: `events.ndjson` idéntico byte por byte |
| `artifacts/uni-decomp/kim-normal/run01` | 94.624 lecturas de Kim; cero diferencias de bytes |

Los tres últimos casos terminaron con código cero, sin truncado, y con 1.201
muestras de la ventana `3900..5100`. El SHA-256 común de las trazas de Ash
run03/run04 es:

```text
d971c3d8363c17f260eed30ef52db9d65b5f640d7a5d7190b4227d44841a62bb
```

> **Corrección del 2026-10-04: ese hash no es reproducible y no debe usarse como
> ancla.** `capture_recomp_uni.py` heredaba en silencio
> `recomp/saves/aw_bios_flash.bin` si existía — estado local, mutable y untracked.
> La flash de BIOS es una **entrada** de la corrida: con otro estado inicial la CPU
> elige otro rival, y con él cambian todas las bases de RAM. Al repetir el guion de
> run03 en x86_64 con ese fichero ausente, el rival fue el selector 3 en vez del 7
> (Kim), el objeto de Ash quedó en `0x8C197594` en vez de `0x8C196A6C` y Sec19 en
> `0x8CDC3200` en vez de `0x8CDC2A00`. La metadata de run03 registraba el hash de
> esa flash *solo si estaba presente*, así que no hay forma de reconstruirla.
>
> Lo que sí reprodujo: `Byte mismatches: 0`, las **1.201 muestras** exactas, los
> tamaños de las cinco secciones y determinismo byte a byte entre repeticiones.
> El mecanismo es sólido; lo que no era reproducible es *una corrida concreta*.
>
> El script ya no hereda esa flash. Nace en blanco salvo `--bios-flash`, y el
> estado inicial se registra siempre en `metadata.json`
> (`initial_bios_flash`). Nueva línea base, con flash en blanco y el guion de
> run03 más `hp@4950`, verificada en tres corridas idénticas:
>
> ```text
> 2893456aede02ebca2d54a28c087a3d578edf5f7f747a9509d1d3708fd30958f
> ```

Cada directorio contiene metadata, hashes del UNI/binario/instrumentación y
saves iniciales, comando, reporte, logs, análisis y captura TA/VRAM. El RTC
guest se fija a uno. La flash activa del usuario no se escribe.

La captura visual de run03/frame 4500 fue reconstruida con Lavapipe: Ash está
en el suelo y Kim de pie, timer 94. Esto explica por qué la pulsación A temprana
no fue el caso normal útil; el recorrido principal comienza con A en frame 4800.
La imagen local es `ash-normal/run03/visual.png`.

```sh
python3 scripts/capture_recomp_uni.py --out artifacts/uni-decomp/ash-normal/nueva \
  --press coin@600,start@660,lp@1200,hp@1320,blowback@1440,lk@1560,hk@1680,lp@1800,hp@1920,blowback@2040,lk@2160,hk@2280,lp@4500,lp@4800,hp@4950
python3 scripts/analyze_recomp_uni.py artifacts/uni-decomp/ash-normal/nueva
```

Para observar el rival, usar `--uni fs_extracted/0018_0007.UNI` y analizar con
`--mapped docs/research/uni-mapped/0018_0007.UNI.mapped.json`.
El selector observado fue `7`, identificado por el catálogo como **Kim**.
No se reutiliza el nombre King de capturas anteriores con otros estados iniciales.

## Bases RAM de Ash comprobadas

La búsqueda compara cada sección completa contra los bytes del archivo,
sin depender de las direcciones históricas de Flycast:

| Sección | Base guest | Bytes |
|---|---|---:|
| Sec4 | `0x8CD30E60` | 4.736 |
| Sec5 | `0x8CD320E0` | 2.592 |
| Sec10 | `0x8CD32E20` | 110.208 |
| Sec11 | `0x8CD4DCA0` | 130.912 |
| Sec19 | `0x8CDC2A00` | 2.368 |

Los valores de todas las lecturas registradas coinciden con los bytes originales.
Los mappings se revalidan cada 120 frames; una discrepancia posterior se registra
como error de evidencia, no se ignora.

La identificación del actor sigue las 12 entradas de `0x8C217FD0`, con puntero
de animación válido y facing 0/2. Ash está en `0x8C196A6C`; Kim en `0x8C19A2C0`.
Las direcciones fijas usadas en sondas antiguas no se presuponen.

## Caso principal: Ash 88

La pulsación A en frame 4800 produjo la carga observada en frame 4802.
El resolvedor `0x8C096016` leyó count y offset de Sec4 en PCs
`0x8C09603A` y `0x8C096044`, con selector 0, flags `0x100` y entrada 60.
El payload comienza en offset 430; la entrada 60 empieza en offset 1586.

| Evento run03 | PC exacto | Lectura |
|---:|---|---|
| 78964 | `0x8C0963BE` | Sec4+1586: `A001` |
| 78965 | `0x8C097E7C` | Sec4+1588: `80`; r5 = Ash+`0x268` |
| 78971 | `0x8C082DB6` | Sec10+11056: primer byte del registro 0 de anim80 |

En el lector de Sec10, r4 apunta a Ash+`0x268`, r5 a la base de Sec10 y r7
al objeto Ash. Esa relación establece identidad del receptor y fortalece el
enlace más allá de la coincidencia temporal entre acción y lectura.

El script conserva los words originales:

```text
A001 0050 A010 A015 A029 A01A 0000 0001 A028 A05C
```

Se observaron lecturas de los seis registros de anim80, en offsets
`11056, 11088, 11116, 11136, 11180, 11200`, y lecturas de los descriptores
Sec11 `174..179`. Estos últimos siguen siendo consumo observado durante la
acción; el análisis no atribuye a cada lectura gráfica un actor por suposición.

Las muestras de Ash 88 fueron frames `4803..4824`, con frame IDs `174..179`.
La máscara cruda de cajas cambia de `0x3F0C` a `0x3F0F`, después a `0x3F0E`
y vuelve a `0x3F0C`. Se conservan también los 70 bytes de cajas del objeto.
No se transforma este recorrido en daño, hitstun o cancelamientos medidos.

## Ampliación y límites

Ash 95 apareció tras B en frame 4950: `Sec4[67] → anim93`, con lecturas de
sus ocho registros y descriptores `231..238`. Las muestras observadas sumaron
38 frames. El caso 88 sumó 22.

Kim proporcionó, entre otros, `action97 → Sec4[69] → anim98` y
`action189 → Sec4[115] → anim134`. Confirma que el direccionamiento se puede
resolver con otro archivo. Kim fue controlado por la CPU: esta corrida no es
una comparación de un normal elegido mediante input manual.

El sampler se ejecuta al detectar cambio de frame en el scheduler; no promete
coincidir con VBlank. `pc_context` conserva el PC de contexto del recomp.
`read_pc` es exacto cuando es distinto de cero, gracias a tags en los accesores
traducidos de los rangos observados. Otros consumidores y el intérprete pueden
tener `read_pc=0`: no se trata ese cero como una dirección de instrucción.

Las fases sin contacto, hit y block no se separaron mediante medición de vida.
Quedan pendientes la escritura precisa del actionID desde input, la aplicación
de cada caja y la decompilación completa de los consumidores grandes. La
captura visual y las muestras no sustituyen esas verificaciones.

## Procesamiento e integración

`scripts/analyze_recomp_uni.py` valida hashes, compara cada lectura con el UNI
y exporta los enlaces por acción junto a scripts y procedencia. Se procesaron
además los **43 UNI** con el exportador existente, sin exclusiones ni errores
de ejecución, en `artifacts/uni-decomp/corpus-audit/`.
Esto comprueba la exportación del corpus; no confirma semántica runtime de los 43.

Los sidecars de Ash y Kim incorporan `runtime_evidence.native_uni_reads`.
El editor expone su resumen en `/api/mapped_info?char=00` y las observaciones
de la acción en `/api/mapped_info?char=00&action=88`; para Kim,
`/api/mapped_info?char=07&action=97`. Los campos desconocidos siguen conservando
sus estados anteriores.

La regeneración que incluye evidencia es explícita. El `--runtime-evidence` toma
el `analysis.json` que `scripts/analyze_recomp_uni.py` re-deriva contra el sidecar
recién exportado; el `metadata.json` de la captura guarda la ruta del UNI de la
máquina original, así que hay que reescribir su campo `uni` al `fs_extracted`
local antes de re-analizar:

```sh
python3 scripts/analyze_recomp_uni.py artifacts/uni-decomp/ash-normal/run03 \
  --mapped docs/research/uni-mapped/0004_0000.UNI.mapped.json
python3 scripts/export_uni_mapped.py fs_extracted --out docs/research/uni-mapped \
  --focus 0004_0000.UNI --runtime-evidence <analysis.json de cada corrida>
```

Ash se remonta con cinco corridas (`close-88-early-jump`, `close-88-block`,
`action-writer-close-hit`, `first-whiff`, `ash-normal/run03`) y Kim con
`kim-normal/run01`; cada una se identifica por el `trace_sha256` de su
`events.ndjson`, que es lo que valida el exportador: rechaza evidencia de otro
archivo/hash, capturas fallidas, truncadas o con diferencias de bytes. Al
regenerar los 43 sidecars el 2026-10-19 las etiquetas `Sec10 anim N record M` se
re-derivaron y salieron idénticas (244 observaciones de Ash, 187 de Kim); las
claves que ningún script produce (`combat_contact`, `creation_cpu_chain`,
`nivose_lk_sec4_creation`, `projectile_air_contact`) se conservaron tal cual. La
regeneración habitual sin ese argumento produce solo el mapa estático y no
conserva automáticamente la evidencia nativa.

## Verificación de herramientas

- Biblioteca C99 compilada con warnings como errores.
- Comparación SH-4/C: 9.672 casos PASS, con retornos, accesos externos y objeto.
- Suite de dispositivos: 46 casos y 918.030 assertions PASS, incluido el nuevo
  caso de lectura RAM por alias y restauración del PC de observación ante excepción.
- Auditoría estructural: siete tests PASS; exportación completa de 43 UNI.
- Dispatcher generado: `gen_dispatch.py --check` PASS.
- Handlers API de Ash 88 y Kim 97 ejercitados sin abrir sockets: respuestas
  200, acción correcta y observaciones filtradas por actionID; ausencia de
  sidecar conserva `available=false`.

Los tests de persistencia existentes usan una ruta temporal fija de una sesión
antigua. La primera corrida falló por ausencia de ese directorio; al prepararlo
bajo `/tmp`, la suite pasó. No fue una diferencia en la flash del juego.

## Siguiente lote

1. ~~Recuperar A028 y el avance de estado hacia `0x8C082D78`.~~
   **Corregido el 2026-10-04: son dos capas distintas.** `0x8C082D78`
   interpreta Sec10 con su propio opcode de 13 operaciones; A028 es un opcode
   de Sec4 y entra por `0x8C096016`/`0x8C097E7C`. Separar en dos tareas. Mapa
   del lado Sec10 y los 13 handlers en
   [la nota de registros](sec10-record-handlers-2026-10-04.md); A028 y el
   despacho de Sec4, en [su nota](sec4-a028-2026-10-04.md). **Ambas mitades
   levantadas y verificadas el 2026-10-04.**
2. Usar la traza positiva de anim80 para recuperar la ruta de cajas y extras
   alcanzada, conservando una función C por función original.
3. Añadir capturas de vida y condiciones de rival controladas para separar
   whiff, hit y block.
4. Identificar el escritor del actionID y cerrar el tramo input→acción.

Ver [el primer lote C y su verificación](../../decomp/kofxi/uni.md).
