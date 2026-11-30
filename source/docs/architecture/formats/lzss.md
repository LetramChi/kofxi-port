# Resultados: Algoritmo LZSS — Verificación y Compresor

## 1. Verificación del Algoritmo de Descompresión

### Parámetros Confirmados

| Parámetro          | Valor                  |
|--------------------|------------------------|
| Flag byte          | LSB-first              |
| Bit = 1            | Byte literal           |
| Bit = 0            | Back-reference 2 bytes |
| Offset             | 12 bits (absoluto en ventana) |
| Length             | 4 bits + 3 (rango 3–18) |
| Ventana            | 4096 bytes             |
| Posición inicial   | 0xFEE                  |
| Codificación bytes | `b0 = offset & 0xFF`, `b1 = ((offset >> 4) & 0xF0) \| ((length - 3) & 0x0F)` |

### Ground Truth: 12/12 PERFECTO

Se verificaron 12 archivos `.lz` contra sus `.dec` conocidos (descomprimidos de referencia):

| Archivo | Descomprimido | Comprimido | Resultado |
|---------|-------------|-----------|-----------|
| 0597_HOW_ASH_000.lz | 96,489 | 29,713 | ✓ PERFECTO |
| 0599_HOW_ASH_001.lz | 98,383 | 30,127 | ✓ PERFECTO |
| 0600_HOW_ASH_002.lz | 30,079 | 10,786 | ✓ PERFECTO |
| 0661_ps_000.lz | 1,821,898 | 626,710 | ✓ PERFECTO |
| 0668_ps_c_00.lz | 65,568 | 34,195 | ✓ PERFECTO |
| 0873_rating.lz | 163,929 | 77,323 | ✓ PERFECTO |
| 0906_ST_00_GP.lz | 1,573,634 | 1,012,828 | ✓ PERFECTO |
| 0929_warning.lz | 299,771 | 108,130 | ✓ PERFECTO |
| 0930_win_000.lz | 462,728 | 176,440 | ✓ PERFECTO |
| 0931_win_b_00.lz | 589,888 | 266,692 | ✓ PERFECTO |
| 0940_win_c_l_00.lz | 249,942 | 91,705 | ✓ PERFECTO |
| 0980_win_c_M_00.lz | 123,006 | 44,077 | ✓ PERFECTO |

Adicionalmente, 301/301 archivos `.lz` del filesystem extraído descomprimen correctamente.

## 2. Comparación con Variante Agartha

Se comparó nuestra implementación contra la variante LZSS descrita en el
reverse-engineering del juego "Agartha" (Dreamcast) y la descripción de ModdingWiki.

### Diferencia clave: Offset Absoluto vs Distancia Relativa

- **KOF XI (nuestra impl):** El offset es una posición **absoluta** en la ventana de 4096 bytes.
  ```
  offset = b0 | ((b1 & 0xF0) << 4)   → posición directa en window[0..4095]
  ```

- **Agartha:** Usa una **distancia relativa** al write pointer del ring buffer.
  ```
  pair = uint16_le(b0, b1)
  length = (pair & 0x0F) + 3
  base   = pair >> 4
  pos    = (write_ptr - base - 1) % 4096
  ```

### Resultados de Prueba: 4 Variantes

| Variante | Archivos OK | Precisión bytes |
|----------|-------------|-----------------|
| **KOF XI (absoluto)** | **12/12** | **100%** |
| Agartha LE16 relativo | 0/12 | 10.6% |
| Agartha v2 (split KOF, relativo) | 0/12 | 19.0% |
| ModdingWiki (output distance) | 0/12 | 10.1% |

**Conclusión:** KOF XI usa offset absoluto en la ventana, no distancia relativa como Agartha.
Son variantes diferentes del mismo algoritmo LZSS base.

## 3. Compresor LZSS

### Implementación

Se implementó `compress_lzss_fast()` en `src/lz_tool.py` con los mismos parámetros
exactos del descompresor. Uso por CLI:

```bash
python3 src/lz_tool.py compress archivo.bin -o archivo.lz
```

### Bug Corregido: Overlapping Back-References

El primer intento del compresor fallaba el roundtrip (compress → decompress ≠ original)
en todos los archivos. El problema:

Cuando un back-reference tiene su rango de lectura superpuesto con la posición de
escritura del descompresor, este lee bytes que ya modificó, creando un patrón repetido
con período `d = (win_pos - match_start) % 4096`.

**Antes (incorrecto)** — compara contra la ventana original:
```python
while window[(s + k) & MASK] == data[i + k]:
    k += 1
```

**Después (correcto)** — simula el comportamiento del descompresor:
```python
d = (win_pos - s) & MASK
if d == 0:
    d = WINDOW_SIZE  # s == win_pos → sin overlap
while k < remaining:
    if k < d:
        if window[(s + k) & MASK] != data[i + k]: break  # normal
    else:
        if data[i + k] != data[i + k - d]: break          # overlap: repite con período d
    k += 1
```

### Roundtrip: 12/12 PERFECTO

Después del fix, todos los archivos pasan el roundtrip perfectamente:

| Archivo | Original | Recomprimido | Ratio | Roundtrip |
|---------|----------|-------------|-------|-----------|
| 0597_HOW_ASH_000.lz | 29,713 | 22,617 | 4.27× | ✓ PERFECTO |
| 0599_HOW_ASH_001.lz | 30,127 | 24,459 | 4.02× | ✓ PERFECTO |
| 0600_HOW_ASH_002.lz | 10,786 | 6,022 | 4.99× | ✓ PERFECTO |
| 0661_ps_000.lz | 626,710 | 552,951 | 3.29× | ✓ PERFECTO |
| 0668_ps_c_00.lz | 34,195 | 18,895 | 3.47× | ✓ PERFECTO |
| 0873_rating.lz | 77,323 | 35,653 | 4.60× | ✓ PERFECTO |
| 0906_ST_00_GP.lz | 1,012,828 | 480,102 | 3.28× | ✓ PERFECTO |
| 0929_warning.lz | 108,130 | 77,757 | 3.86× | ✓ PERFECTO |
| 0930_win_000.lz | 176,440 | 120,328 | 3.85× | ✓ PERFECTO |
| 0931_win_b_00.lz | 266,692 | 188,507 | 3.13× | ✓ PERFECTO |
| 0940_win_c_l_00.lz | 91,705 | 73,426 | 3.40× | ✓ PERFECTO |
| 0980_win_c_M_00.lz | 44,077 | 34,814 | 3.53× | ✓ PERFECTO |

El compresor produce archivos **más pequeños** que los originales en todos los casos,
lo cual indica que el compresor original del juego usaba una heurística más rápida
pero subóptima.

## 4. Archivos Relevantes

| Archivo | Propósito |
|---------|-----------|
| `src/lz_tool.py` | Herramienta principal: descompresión + compresión LZSS |
| `lz_compare_algorithms.py` | Comparación de 4 variantes LZSS contra ground truth |
| `lz_roundtrip_test.py` | Test roundtrip compress → decompress |
| `agartha_lzss.md` | Documentación de referencia internet (Agartha/ModdingWiki) |
| `rom_samples/graficos/*.dec` | Archivos ground truth descomprimidos |
