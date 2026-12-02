# R05 · Frente B: redundancia en `decode_texture` — 27-oct-2026

## Resultado

Se instrumentó el caché de texturas con un contador diagnóstico reversible
(`DREAM_TEXTURE_STATS`, off por defecto) que clasifica cada llamada a
`decode_texture` según si reprodujo píxeles idénticos a la decodificación previa
de la misma clave. En el replay corto de 5 200 frames, de **122 750
decodificaciones solo 402 (0,33 %) fueron redundantes**; 110 287 (89,85 %)
produjeron píxeles distintos, es decir reflejan un cambio real de los bytes de
origen.

Conclusión: **no hay redundancia explotable**. La decodificación sigue cambios
reales de VRAM, no trabajo repetido evitable. Se cierra B con evidencia negativa;
no se reintenta caché/scratch de decodificación. R05 permanece abierto.

## Receta e identidad

```powershell
$env:DREAM_TEXTURE_STATS="1"
python scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261027T040623.410322Z `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --max-frames 5200 --present-mode immediate --scale 1 --allow-binary-mismatch `
  --out artifacts/performance/r05-texture-stats2-20261027
```

- El renderer de texturas necesita la ruta de ventana; con `--headless` no hay
  `decode_texture`. Se usó el mismo modo opt-in (immediate + linear, scale 1) de
  los frentes previos; las corridas instrumentadas sirven solo para conteos, no
  para tiempos.
- Ejecutable SHA-256: `8155dbefcdffd135149a4efc4c0ccdeddcb27323df5433c77117dad0e4569a2c`
  (incluye los parches diagnósticos 0054 y 0055).
- Contador: `recomp/patches/0055-texture-decode-stats.patch` (solo
  `render/src/vk/texture_cache.cpp`; la variable apagada deja el comportamiento
  intacto).
- Artefactos: `artifacts/performance/r05-texture-stats2-20261027` (instrumentada)
  y `.../r05-texture-stats-off-20261027` (control con la variable apagada).
- Replay fuente: `artifacts/freeplay-windows/20261027T040623.410322Z`.

## Clasificación de decodificaciones

El caché ya evita decodificar una textura mientras su entrada esté limpia. Tras
una invalidación, la entrada queda `dirty` y se re-decodifica cuando vuelve a
muestrearse. La firma de comparación es un hash FNV-1a de los píxeles decodificados
de la misma clave.

| Clase | Llamadas | % del total |
|---|---:|---:|
| Cambio real (píxeles distintos) | 110 287 | 89,85 % |
| Primera vez de esa clave | 12 061 | 9,83 % |
| **Redundante (píxeles idénticos)** | **402** | **0,33 %** |
| Fallidas | 0 | 0 |

Por ruta: `dirty_refresh = 121 485` (99,0 %) y `new_key = 1 265` (1,03 %). Es
decir, la re-decodificación no viene de claves nuevas sino de refrescos de
entradas marcadas sucias.

## Origen de las invalidaciones

| Evento | Conteo |
|---|---:|
| `invalidate()` completo | 2 |
| Cambios de paleta (`set_palette`) | 148 |
| `invalidate_range` (write-back) | 0 |
| Seguimiento de VRAM (`invalidate_changed_vram`) | 4 882 llamadas, 3 501 rangos cambiados, **118 737 entradas marcadas sucias** |

La fuente dominante es el seguimiento de VRAM: ~24 entradas marcadas sucias por
llamada (una por frame). El guest **cambia bytes de VRAM que las texturas leen
cada frame** (actualizaciones de datos de textura / doble búfer), y la
invalidación por bytes de fuente (parche 0039) ya descarta solo las entradas cuyos
bytes realmente difieren. El hash de píxeles confirma que esos refrescos producen
contenido distinto en el 99,6 % de los casos con historial.

## Interpretación

- El caché no está desperdiciando decodificaciones: la inmensa mayoría refleja
  cambios reales de origen. Una caché por contenido (reutilizar la decodificación
  cuando el hash de origen no cambió) ahorraría como máximo 0,33 % de las llamadas.
- El 7,43 % de tiempo de perfil en `decode_texture` es trabajo genuino de
  conversión de formato sobre texturas que el guest reescribe, no repetición.
- La paleta deja de ser un sospechoso: 148 cambios en 5 200 frames y, ya desde el
  parche anterior, solo marcan sucias las texturas indexadas; su redundancia
  medida es marginal.

## Verificación de equivalencia

- Con la variable **apagada**, `events.ndjson`, `console-flash-final.bin` y
  `replay-audio.wav` coinciden byte a byte con la corrida instrumentada (SHA-256
  idénticos) y con los artefactos del frente A.
- Los 5 207 registros de cuerpo de `events.ndjson` coinciden línea a línea con la
  grabación fuente previa al cambio.
- El resumen `texture stats:` solo aparece con la variable activa.
- Regresiones `kofxi.devices`, `kofxi.resume` y `kofxi.texture_cache`: 3/3 PASS.
- `git diff --check`: limpio.

## Límites

- Un tramo libre de 5 200 frames (menú), no combate ni sesión completa. La tasa de
  redundancia puede diferir en escenas con más render a textura.
- La firma es un hash de píxeles; no distingue un cambio de origen que no altere
  la salida (raro) ni mide el coste por decodificación.
- Las claves recicladas de imagen cuentan como primera vez, lo que puede
  subestimar ligeramente la redundancia; aun así el 99,6 % de los refrescos con
  historial cambia de píxeles.
- Un PASS del mismo runtime es regresión, no equivalencia SH-4 independiente.

## Decisión y siguiente

Frente B **cerrado con evidencia negativa**: la decodificación de texturas no es
redundante y no procede una caché por contenido. Se registra, no aceptado, que la
tasa de refrescos podría revisarse en una escena con render a textura real si
apareciera. Sigue el frente C (overrides kernel `0x8C03C6E4`/`0x8C022EE8`), con
la pregunta previa de si su tiempo es lógica o espera, y el frente D (ARM7/DSP).
