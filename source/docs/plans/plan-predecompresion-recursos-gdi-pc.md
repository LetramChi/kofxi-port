# Plan: pre-descompresión de recursos para la GDI y el port PC

**Estado:** propuesta de trabajo, sin cambios en el orden del plan maestro.
**Relación con el maestro:** frente lateral especializado. No sustituye P1–P6 ni
C0–C3; sus resultados no cierran paquetes del maestro. La línea "parches a la GDI
de Dreamcast" es una línea de producto separada, como los parches al ROM AW.

## 1. Objetivo

Reducir el coste de CPU de decodificar recursos en el juego, evaluando dos
caminos distintos:

1. **Dreamcast/GDI:** pre-descomprimir total o selectivamente los recursos
   `.lz`/DMX y enseñar al código SH-4 a usarlos sin pasar por el decoder LZSS.
2. **Port PC/recomp:** decodificar en tiempo de build y cargar assets nativos,
   sin LZSS en runtime.

El plan no asume que pre-descomprimir sea siempre mejor. Primero mide; si el
decoder no es un cuello de botella, se queda en la medición y en el pipeline PC.

## 2. Evidencia de partida

### 2.1 Formato

El LZSS de KOF XI está confirmado en
[`architecture/formats/lzss_formatos.md`](../research/lzss_formatos.md):

- `u32 LE` al inicio = tamaño descomprimido.
- Grupos de 8 tokens con byte de flags MSB→LSB.
- Flag 0: literal; flag 1: back-reference de 1 byte.
- Ventana máxima de 16 bytes, no 4 KB.
- `lz_tool` ya decodifica y recodifica; `dmx-pack` reconstruye contenedores.

No todos los `.lz` descomprimen al mismo tipo: algunos producen `GBIX/PVRT` y
otros `maz`. La extensión `.lz` identifica al loader, no garantiza el algoritmo
físico ni el formato de salida. Antes de pre-descomprimir hay que clasificar cada
familia con el decodificador real.

### 2.2 Corpus medido (2026-11-14)

Sobre `fs_extracted` (solo `.lz`, `.dmx` y `.dm` con tabla válida):

| Dato | Valor |
|---|---:|
| Recursos | 307 |
| Comprimido | 35.4 MB |
| Descomprimido | 104.2 MB |
| Ratio global | 2.94× |
| Crecimiento si se pre-descomprime todo | +68.8 MB |

Los mayores: `0567_dmoOpening_00.dm` (4.93 MB → 16.30 MB), `how_*` y `ps_*`
(~0.3–0.6 MB → 2 MB), `ST_*_GP` (~0.8–1.0 MB → 1.5 MB). El resto son recursos
pequeños de UI, victoria y escenarios.

Esto es solo LZSS: los `.UNI`, `.PAL`, `.ADX`, `.PVR` y demás no están en esta
cuenta. Pre-descomprimir `.lz` no elimina el parseo posterior de PVR/MAZ/UNI.

### 2.3 GDI actual

| Dato | Valor |
|---|---|
| `track04.iso` | código EPR descifrado, 1.19 MB |
| `track03.iso` | `0x96000` de cabecera + `0xE000000` (224 MB) de MPR/G1ROM + 16 KB de ajustes |
| `track03` total | 235 511 808 B |
| `track04` LBA | 450 000 (hay margen hasta ~405 000 sectores para track03) |
| Ajustes | `SXA_TOTAL_TIME`, `SXA_CREDIT_CONF`, etc. al final |

El MPR está **descifrado** y su tabla G1ROM es la original; el repack con
`g1rom_fs` puede cambiar offsets y tamaños. El bloque de ajustes del final es
una restricción: si el MPR crece, hay que moverlo o actualizar el offset que use
el loader.

### 2.4 Lo que falta confirmar

- La dirección real del decoder LZSS en la GDI y sus call sites. La nota de
  `DECORD_TASK` (`0x8C0EC3DC`) apunta a una tarea; en `track04` esa dirección no
  decodifica como el prólogo del decoder (parece datos). Hay que localizar la
  función real con Ghidra/Flycast antes de parchear nada.
- Si el loader asigna buffers por tamaño de archivo o por tamaño declarado en el
  header LZSS.
- Si el juego descomprime al cargar o durante el frame.
- La velocidad real de GD-ROM y el coste real del decoder en SH-4.
- Si el loader usa constantes fijas para 224 MB, `0x96000` y el trailer.

## 3. Decisión que hay que tomar

Antes de escribir código de producción, el plan decide entre cuatro rutas:

| Ruta | Ventaja | Coste/riesgo | Cuándo elegirla |
|---|---|---|---|
| **A. Decoder más rápido** | No cambia datos ni tamaño; bajo riesgo | Hay que optimizar SH-4; ganancia incierta | Si el decoder pesa pero el ancho de banda es el límite |
| **B. Pre-descomprimir selectivo** | Quita CPU en assets grandes/frecuentes | Crece el disco; cambia tabla/loader; más lectura | Si el decoder pesa y hay margen de banda |
| **C. Pre-descomprimir todo** | Máxima simplicidad de código de juego | +69 MB; picos de lectura; RAM; trailer | Solo si la medición lo justifica |
| **D. Pipeline PC** | Fácil, sin restricciones de GD-ROM | No aplica a la GDI | Siempre, en paralelo |

**Regla:** la ruta A se prueba primero. La B solo para recursos que la medición
marque como caros. La C no se plantea hasta tener datos de A y B.

## 4. Formato propuesto para pre-descomprimido

Para la GDI, la opción menos invasiva es mantener el archivo en el G1ROM y
marcarlo:

```text
u32 header = 0x80000000 | uncompressed_size
raw bytes (uncompressed_size)
```

- El bit 31 no se usa en los tamaños reales (máximo 16 MB).
- El decoder comprueba `header & 0x80000000`:
  - si está: `memcpy(dst, src + 4, size)`;
  - si no: LZSS actual.
- El tamaño del archivo en la tabla G1ROM pasa a `4 + uncompressed_size`.
- El `u32` declarado sigue siendo el tamaño de salida, así los callers no
  cambian su contrato.

Alternativas descartadas por ahora:

- **Sidecar/cache aparte:** obliga a un loader propio y a duplicar datos.
- **Comprimir con otro algoritmo:** el juego solo entiende LZSS; habría que
  parchear más.
- **Quitar el header:** rompe callers que leen el tamaño declarado.

Para DMX/DM, cada slice es un `.lz` independiente. Hay dos opciones:

1. Pre-descomprimir cada slice y actualizar la tabla de 12 B (offset y tamaño).
2. Dejar el contenedor y parchear el decoder de slice con el mismo flag.

La opción 1 es más limpia si se reconstruye con `dmx-pack`; la 2 evita mover
offsets pero obliga a que el parser acepte slices raw.

## 5. Integración en el código Dreamcast

### 5.1 Datos

1. Clasificar cada `.lz` con `lz_tool` y el corpus de `fs_extracted`.
2. Elegir el subconjunto (empezar por 2 recursos: un `ps_*` y un `ST_*_GP`).
3. Generar el `.lz` raw con header marcado.
4. Reempaquetar el MPR con `g1rom_fs.repack` (alineación 0x800, tabla nueva).
5. Reconstruir `track03.iso`: cabecera `0x96000` + MPR + trailer de ajustes.
6. Actualizar el `.gdi` solo si cambia el LBA de `track04`; con +69 MB no
   debería hacer falta, pero hay que comprobarlo.
7. Verificar que el bloque de ajustes sigue localizable por el loader.

### 5.2 Código

1. Localizar la función LZSS real y sus llamadas (Ghidra + Flycast/GDB).
2. Añadir la comprobación del bit 31 en la entrada del decoder.
3. Si el decoder se llama con `(src, dst)` y el tamaño está en `src[0]`, el
   `memcpy` no necesita más contexto.
4. Probar primero con un recurso que se cargue en un menú/escena controlada.
5. Medir: tiempo de carga, tiempo de frame, bytes leídos de GD-ROM, RAM pico.
6. Si el loader valida el tamaño comprimido o el CRC, actualizar esa validación.
7. No tocar el camino de audio/ADX salvo que la medición lo pida.

### 5.3 Memoria y caché

- Si el juego reserva por el tamaño declarado en el header, el buffer de destino
  no cambia; hay que confirmarlo en D1. Si reserva por tamaño de archivo, el
  cambio es más invasivo.
- El archivo en disco crece; la caché de GD-ROM puede tardar más en llenarse.
- Si el loader lee por bloques de 2048 B, un archivo raw de 2 MB son ~1000
  sectores; conviene medir si el juego lo carga de una vez o por streaming.
- El límite de 16 MB de RAM no cambia; el pico depende de cuántos recursos
  simultáneos haya.

## 6. Integración en el port PC / recomp

### 6.1 Port nativo

1. Pipeline de build: `lz-decode` para `.lz`, `dmx-extract` para DMX/DM.
2. Parsear PVR/MAZ/UNI/PAL a formatos nativos con las herramientas existentes
   (`pvr_tool`, `pal_uni_parser`, `lz_tool`, `kofxi_resource_tool`).
3. Generar un manifiesto `nombre lógico -> archivo -> tipo`.
4. El runtime carga el asset nativo; no hay LZSS ni G1ROM.
5. Mantener el asset original como referencia de fidelidad.

### 6.2 Recomp

El recomp ejecuta código guest, así que hay dos variantes:

- **Fiel:** dejar el LZSS guest y optimizar solo el host (texturas, etc.).
- **Mod:** enganchar el decoder guest o alimentar buffers pre-decodificados;
  exige comparar contra la ruta fiel y declararlo como cambio de producto.

No se debe presentar la variante mod como "misma fidelidad" sin comparación
independiente.

## 7. Paquetes de trabajo

| ID | Paquete | Entregable | Criterio de salida |
|---|---|---|---|
| D0 | Inventario y clasificación | Tabla de 307 recursos, familias, tamaños, ratio, FNV/SHA | 100 % clasificado; controles DMO/MAZ/PVR incluidos |
| D1 | Localizar decoder y loader | Dirección real, call sites, contrato de buffers, constantes del loader | Función identificada y reproducida en un caso |
| D2 | Medición base | Perfil de escenas: boot, select, combate, win, opening | Informe con CPU, GD-ROM, RAM, p99/max; go/no-go |
| D3 | Prototipo A (decoder rápido) | Decoder SH-4 optimizado, mismos bytes de salida | Paridad de salida; mejora medida o descarte |
| D4 | Prototipo B (2 recursos) | GDI con `ps_*` y `ST_*_GP` raw; build que arranca y juega | Paridad visual/audio; sin regresión de frames |
| D5 | Extensión selectiva | Lista de recursos que pasan el umbral | Mejora agregada; tamaño de track03 dentro de GD-ROM |
| D6 | Pipeline PC | Asset pack decodificado + manifiesto + loader | El port carga sin LZSS; paridad de recursos |
| D7 | Informe y decisión | Resultados, límites, recomendación | Actualiza este plan y el informe fechado |

**Orden:** D0 → D1 → D2. D3 y D6 pueden ir en paralelo. D4 solo después de D2
con go. D5/D7 al final. D2 es un **kill switch**: si el decoder no es un cuello
de botella, no se implementa la pre-descompresión en Dreamcast.

## 8. Criterios de aceptación

- **Corrección:** el decoder pre-descomprimido produce bytes idénticos al
  decoder original para cada recurso del corpus; PVR/MAZ/UNI se ven igual.
- **Runtime:** el juego arranca, entra a combate, cambia de escenario y reproduce
  audio sin errores; no hay accesos sin mapear nuevos.
- **Rendimiento:** se reportan p99 y máximo de frame, tiempo de carga y bytes de
  GD-ROM. Se acepta una mejora solo si no degrada el peor frame ni el audio.
- **Memoria:** pico de RAM ≤ el original + margen declarado; sin fugas por
  recurso.
- **Tamaño:** `track03` sigue por debajo del LBA de `track04` y del límite de
  GD-ROM; el trailer de ajustes sigue accesible.
- **PC:** el asset pack se genera de forma reproducible y el runtime no llama al
  LZSS; comparación visual/audio contra la ruta original.

## 9. Riesgos

| Riesgo | Efecto | Mitigación |
|---|---|---|
| El decoder no es el cuello de botella | Trabajo inútil | D2 antes de D3/D4 |
| Más lectura de GD-ROM empeora la carga | Regresión | Medir bytes/tiempo; pre-descomprimir solo lo frecuente |
| El loader usa el tamaño comprimido | No carga el raw | Inspeccionar D1; actualizar tabla y validaciones |
| Constantes fijas de 224 MB / trailer | La GDI no arranca | D1 localiza constantes; reconstruir track03 con cuidado |
| El bloque de ajustes se mueve | Se pierden ajustes | Mantenerlo al final o actualizar el offset |
| RAM de 16 MB | Picos al pre-descomprimir | Selección por tamaño; medir pico |
| Fidelidad del recomp | Cambio de comportamiento | Ruta fiel por defecto; mod opt-in y comparado |
| Formato `.lz` heterogéneo | Decodificación incorrecta | Clasificar familias antes de convertir |

## 10. Artefactos y herramientas

- `scripts/kofxi_resource_tool.py` (`lz-decode`, `lz-encode`, `dmx-extract`,
  `dmx-pack`, `pvr-indexes`).
- `src/lz_tool.py`.
- `src/g1rom_fs.py` (`repack`, `write_mpr_data_to_decrypted`).
- `scripts/kofxi/port_madgear_to_gdi.py` como ejemplo de reconstrucción de
  `track04` (no toca `track03`).
- `fs_extracted/` como corpus de entrada.
- Flycast/GDB o hardware para medir SH-4; `KOFXI_*` del recomp para el lado PC.

## 11. Preguntas abiertas

1. ¿El decoder LZSS real está en `track04` y es el mismo que el de Atomiswave?
2. ¿El loader lee el tamaño del archivo de la tabla G1ROM o del header LZSS?
3. ¿La descompresión ocurre al cargar o por frame?
4. ¿Cuánto tarda el decoder en SH-4 por MB y cuánto cuesta leer ese MB extra de
   GD-ROM?
5. ¿El juego reutiliza buffers entre recursos o reserva por archivo?
6. ¿El bloque de ajustes del final de `track03` se lee por offset fijo?
7. ¿Merece la pena pre-descomprimir también PVR/MAZ a un formato de subida
   directa, o solo quitar LZSS?

## 12. Referencias

- [`plan-maestro-decomp-port.md`](plan-maestro-decomp-port.md)
- [`plan_experimentos_lzss_recursos.md`](plan_experimentos_lzss_recursos.md)
- [`architecture/formats/lzss_formatos.md`](../research/lzss_formatos.md)
- [`architecture/formats/g1rom-filesystem.md`](../architecture/formats/g1rom-filesystem.md)
- [`plan-modos-precarga-rendimiento.md`](plan-modos-precarga-rendimiento.md)
- [`cifrado-firmas-verificacion-2026-11-14.md`](../research/rom/cifrado-firmas-verificacion-2026-11-14.md)
