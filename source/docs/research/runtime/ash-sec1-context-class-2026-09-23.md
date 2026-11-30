# Captura runtime de la clase de contexto Sec1 — 2026-09-23

## Resultado

La sonda `scripts/capture_sec1_context_class.py` capturó 40 llamadas
completas a `uni_descriptor_context_classify` (`0x8C0B6388`), emparejando el
breakpoint de entrada con su `rts` en `0x8C0B6434`.

Distribución observada del valor retornado:

| Clase | Veces |
|---|---:|
| `0x00` | 20 |
| `0x20` | 11 |
| `0x40` | 9 |

Descriptores usados:

| `r4` | Veces | Índices `r6` observados |
|---:|---:|---|
| `10` | 24 | `0`, `24`, `95`, `134`, `0xFFFF` |
| `14` | 16 | `0`, `188` |

La pareja más frecuente fue `(descriptor=10, índice=95, clase=0x20)` con
nueve observaciones; `(14, 188, 0x40)` también apareció nueve veces. El
resultado confirma en vivo que la función no es solamente un artefacto del
desensamblado: recibe selectores/índices reales y devuelve las clases que los
callers consumen.

## Límites de la captura

La sonda leyó `actionID`, `charID` y `actionCategory` desde el valor por defecto
`0x8C196D3C`. En esta sesión esos campos produjeron valores incoherentes
(`actionID` fuera del dominio de Ash y `charID=0`), por lo que se conservan en
el NDJSON como diagnóstico, pero no se usan para asociar todavía una clase a
una acción de gameplay. La evidencia positiva de esta captura queda limitada
a:

- llamada real a `0x8C0B6388`;
- argumentos `r4..r7` observados;
- retorno y nibble de clase;
- emparejamiento entrada→retorno sin pérdida.

Esto tampoco demuestra qué campo físico del UNI corresponde a cada descriptor:
la fórmula de dos niveles y la lectura `registro + 0x50` siguen siendo la
interpretación estática confirmada por Ghidra. El próximo experimento debe
resolver el player/object pointer activo antes de cruzar estas filas con
`actionID`, y luego repetir con una acción normal, una transición y una ruta
auxiliar.

## Reproducción

Con Flycast-GDB ya iniciado y un estado activo:

```bash
make probe-sec1-context COUNT=40 \
  OUTPUT=docs/research/runtime/ash-sec1-context-class-2026-09-23.ndjson
```

La captura cruda está en
`ash-sec1-context-class-2026-09-23.ndjson`; cada fila contiene
`r4_descriptor`, `r5_subindex`, `r6_record_index` (nombre histórico),
`r7_extra_arg`, `context_class` y `context_class_nibble`. La revisión del
decompilado confirma que ese `r6` es `Sec1 word[0]`, usado como desplazamiento
adicional en la lectura, no un índice de registro. Las capturas nuevas usan el
nombre corregido `r6_record_word0`.

**Nivel:** `confirmed-runtime` para la frontera entrada/retorno y las clases
observadas; `unknown` para la asociación de clase con nombres de gameplay y
para los campos de acción leídos desde el player base por defecto.

Después de esta captura, la sonda fue corregida para descubrir dinámicamente
los objetos mediante la tabla de punteros `0x8C217FD0`; el NDJSON conservado
arriba pertenece a la versión anterior y se mantiene sin reescritura para que
la evidencia sea auditable. Las próximas capturas ya no dependerán de ese
player base fijo.

Una repetición posterior usando `Debug.GDBPort=3264` y timeout de 60 s no
produjo filas: Flycast seguía en la secuencia MPR/DMA del bootstrap. Esto es
un resultado inconcluso de disponibilidad de escena, no un control negativo
del clasificador ni de los jugadores dinámicos.

La sonda quedó ampliada para conservar, cuando están disponibles, la
resolución intermedia `selector → clase → fila de stride 0x98 → subtabla →
registro → record+0x50+r6`. Esas direcciones permiten comparar la instancia
cargada con el layout del `.UNI`; una fila con
`descriptor_resolution_error` se mantiene como incompleta y no se promociona
a correlación positiva.

## Repetición corregida

La repetición posterior con la sonda corregida (r6=`record_word0`) y el puerto
3264 volvió a obtener cero filas: el log de Flycast alcanzó más de 59.000
operaciones MPR/DMA antes de terminar, sin llegar a `0x8C0B6388`. Esto
reproduce el problema de disponibilidad de escena del savestate y no contradice
la evidencia positiva histórica de la frontera entrada/retorno.
