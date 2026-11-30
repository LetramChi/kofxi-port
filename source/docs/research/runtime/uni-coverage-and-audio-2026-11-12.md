# UNI — cobertura por sección y estado del audio ADX (12-nov-2026)

**Alcance.** Responder a dos preguntas: ¿qué queda por decodificar del `.UNI`?
y ¿cómo se asocian los sonidos ADX? **Resultado breve:** el recorrido
comando→acción→animación→sprite está cerrado, pero el `.UNI` tiene secciones
de estado, scripts auxiliares, gráficos SOSB/SOSP y pistas de cues que siguen
parcialmente decodificadas. El `.UNI` **no contiene audio**: los ADX son
archivos aparte (359, 300 voces + 37 BGM) y el puente estático desde una
acción/cue a un ADX concreto **no está validado**; el mejor candidato es la
sub-tabla 6 de Sec18.

## 1. Cobertura del `.UNI`

| Sec | Contenido | Estado | Evidencia |
|---|---|---|---|
| 0 | Configuración / descriptor de personaje | Parcial: fila, punteros, bloque de cuerpo | `uni_8c0bcee8`, `uni_8c0bcf20` |
| 1 | Tabla de comandos (4 listas + registros de 22 B) | **Decodificada** | [tablas](r01-command-tables-207-210-2026-11-12.md) |
| 2 | Dominio de acciones (Sec2) | Estructura identificada, semántica parcial | `uni-mapped` |
| 3 | Estado/flags por acción (64 registros de 18 B) | Parcial | parser / docs |
| 4 | Scripts de acción (opcodes `A0xx`) | **Decodificada** (opcodes finos parciales) | [cadena](uni-animation-reference-chain-2026-11-12.md) |
| 5 | Dispatch acción → entrada Sec4 | **Decodificada** | idem |
| 6–9 | Scripts/tablas auxiliares | Parcial (Sec6/Sec8 candidatas) | `uni-animations.md` |
| 10 | Animaciones y frames | **Decodificada** | parser |
| 11 | Descriptores de sprite (TD) | **Decodificada** | parser |
| 12 | Cabecera de banco de sprites (32 B) | Entendida como cabecera | parser |
| 13, 15 | Páginas SOSB | Estructura identificada; render parcial | `uni-animations.md` |
| 14, 16 | SOSP / coordenadas | Estructura identificada | `uni-mapped` |
| 17 | Tablas de combate (daño/hitstun) | Heurística; la verdad es por hitbox | `hitbox-damage-record` |
| 18 | 6 sub-tablas; cues por acción | **Parcial**: estructura sí, semántica no | §2 |
| 19 | Categorías por acción | Parcial | `uni-hitstun-static` |
| 20 | Tabla adicional (no todos los UNI la tienen) | Sin semántica cerrada | `uni-mapped` |
| 21 | Ausente en el corpus | — | `coverage` |
| 22 | Tiles 8×8 4bpp | **Decodificada** | parser |

En corto: **el camino de gameplay y animación está cerrado**; lo que falta es
semántica fina de Sec3/17/18/19/20, los opcodes de Sec4 que no son `A001`, y
el render exacto de SOSB/SOSP (Sec13–16). No es un archivo "a medias": es un
contenedor con capas de distinta madurez.

## 2. La pista de cues de Sec18 (candidata a sonido)

Sec18 tiene 6 sub-tablas; la **6** es una tabla de 256 offsets (estilo Sec19)
que apunta a registros delimitados por `0xFF`. El puntero runtime
`player+0x208` la recorre durante la acción (cursor ~1 byte/frame). Es la
pista de eventos por acción y el mejor candidato a SFX/voz.

Ejemplos (pares tipo `frame, valor`):

| Acción | Ash | Tizoc | Adelheid |
|---:|---|---|---|
| 1 | `00 50` | `00 50` | `00 50` |
| 10 | `05 53 6d` | `05 53 6d` | `05 53 6d` |
| 50 | `0a 57` | `0b 57` | `0b 57` |
| 100 | `07 68 59 84` | `98 6d` | `28` |
| 150 | (vacío) | (vacío) | `46 e6 45 85 89 d1 90 d2 91` |

Las primeras acciones son comunes a todos (pasos/golpes genéricos); a partir
de ~100 cada personaje diverge. Los valores bajos (`0x50`, `0x53`, `0x57`,
`0x5f`, `0x68`, `0x6d`, `0x84`, `0x93`) caen en el rango de los 167 ADX, pero
**no se puede concluir** que sean IDs de ADX: `0x57` y `0x84` son BGM de
108 s y 18 s, no voces de ataque. Probablemente son **IDs lógicos de sonido**
que un tabla intermedia traduce a ADX/OSB.

## 3. Inventario ADX

| Dato | Valor |
|---|---|
| Archivos | **359** (`ADX0000`–`ADX0166`) |
| Voces | **300** mono 18 kHz, ~0,3–2,5 s |
| BGM | **37** estéreo 24 kHz, 10–120 s (p. ej. `ADX0057` 108 s, `ADX0084` 18 s) |
| Otros | 22 (duración/tasa fuera de los dos grupos) |
| Por personaje | `ADX0000`–`ADX0027` (una voz corta por personaje) |
| Bancos extra | `ADX0028`–`ADX0031` (grupo 0028/0030/0031) |
| Carga | el juego construye `ADX%04X.ADX` (cadena en RAM `0x8C111480`) |
| Dispatcher | `0x8C0A1E8C` conmuta por `(id>>8)&0xF` (0, 1, 4) y llama a `0x8C0BC688/694/6D4` |

La cadena `ADX%04X.ADX` está referenciada desde `0x8C0A1FA0` y `0x8C0A2768`
(pools del cargador de sonido). El dispatcher no recibe un ID de ADX directo:
recibe un **id de sonido** y resuelve el banco por la categoría alta.

## 4. Qué falta para cerrar el audio

1. **Sec18 sub-tabla 6 → dispatcher:** trazar en runtime `player+0x208` y ver
   qué valor se pasa a `0x8C0A1E8C`; cruzar con la carga de `ADX%04X.ADX`.
2. **Tabla lógica de sonidos:** si los cues no son ADX directos, localizar la
   tabla que traduce `id lógico → ADX/OSB`.
3. **Sec4:** comprobar si `A01A`, `A01C` o `A099` disparan sonido (hoy se
   interpretan como efectos/ramas).
4. **OSB/SNB:** el banco `Common.OSB` (65 programas) y los `.snb` siguen sin
   puente validado; el doc de audio del 26-oct ya lo dejaba abierto.

## 5. Límites

- **No hay audio dentro del `.UNI`**: ni PCM ni ADPCM; sólo IDs/eventos.
- **La coincidencia cue↔ADX no es prueba**: `0x57`/`0x84` son BGM.
- **La tabla lógica de sonido no está localizada.**
- **Sin Mac/Flycast**: no se observó reproducción de un clip en runtime.
- **No cierra R01.**

## 6. Evidencia

- Cobertura: `docs/architecture/formats/uni-animations.md` (§4.5, §9) y
  `docs/research/runtime/runtime-inventory.md`.
- Cues: Sec18 sub-tabla 6, offsets `+0x10` (u16[6]) y sub-tabla en
  `+0x10+u16[5*2]`; registros `0xFF`-delimitados.
- ADX: `fs_extracted/_manifest.txt`, cabeceras ADX (BE, `0x8000`), 359
  archivos; `ADX%04X.ADX` en RAM `0x8C111480`; dispatcher `0x8C0A1E8C`.
- Audio previo:
  [`audio-osb-snb-dmb-2026-10-26.md`](../audio-osb-snb-dmb-2026-10-26.md)
  (sin puente UNI→ADX/OSB/SNB validado).
