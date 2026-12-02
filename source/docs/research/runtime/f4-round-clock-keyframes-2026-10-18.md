# Reloj de ronda en keyframes (prueba estática)

> Prueba de §1.3 de `f4-ai-match-remaining-2026-10-11.md`, hecha sobre los
> keyframes de arcade ya capturados. Sin runtime; solo lectura de bytes.
> Datos completos: [`f4-round-clock-keyframes-2026-10-18.json`](f4-round-clock-keyframes-2026-10-18.json).

## Resultado

Las tres direcciones candidatas están **vivas**:

| dirección | comportamiento observado |
|---|---|
| `0x8C131E2C` | se mueve con el reloj; 79, 59, 67, 51, …; 0 en los resets |
| `0x8C27CB78` | espeja el reloj; **99 en los resets** (14400, 28800) |
| `0x8C27CB7E` | espeja el reloj; 0 cuando el reloj está en 0 |
| `0x8C27CB90` | `scene_counter` sigue **0** en todos los keyframes |

Captura `20261010T020041.480546Z`:

| frame | `131E2C` | `27CB78` | `27CB7E` |
|---:|---:|---:|---:|
| 1044 | 0 | 0 | 0 |
| 3600 | 79 | 79 | 79 |
| 5870 | 59 | 59 | 59 |
| 6786 | 59 | 59 | 59 |
| 10800 | 67 | 67 | 67 |
| 12792 | 51 | 51 | 51 |
| 13702 | 51 | 51 | 51 |
| 14400 | 0 | **99** | 0 |
| 18000 | 65 | 65 | 65 |
| 19570 | 53 | 53 | 53 |
| 20653 | 53 | 53 | 53 |
| 21600 | 97 | 97 | 97 |
| 25200 | 58 | 58 | 58 |
| 26992 | 43 | 43 | 43 |
| 28290 | 43 | 43 | 43 |
| 28800 | 0 | **99** | 0 |
| 32400 | 62 | 62 | 62 |

Captura `20261010T140935.195789Z`:

| frame | `131E2C` | `27CB78` | `27CB7E` |
|---:|---:|---:|---:|
| 1146 | 0 | 0 | 0 |
| 3600 | 80 | 80 | 80 |
| 7200 | 45 | 45 | 45 |
| 7385 | 45 | 45 | 45 |
| 8678 | 45 | 45 | 45 |
| 10800 | 86 | 86 | 86 |
| 13318 | 64 | 64 | 64 |

## Lectura

- El candidato del cheat **sí mapea** al reloj de este build.
- `0x8C27CB78` es el indicador más fiable del **reset a 99**; `0x131E2C` y
  `0x27CB7E` pueden leerse 0 en el mismo keyframe.
- `0x8C27CB90` no es el reloj (0 en todos los dumps), como ya advertía el plan.
- Los keyframes son snapshots: no dan la cadencia por frame. Para eso sigue
  haciendo falta el diferencial por frame del punto 2 del plan.

## Consumidor identificado

Traza con `KOFXI_UNI_READ_RANGE=8c131e2c:8c131e30` y la sonda activa
(escenario A, 60..479):

| lecturas | dirección | caller (`ctx_pc`) | lector |
|---:|---|---|---|
| 419 | `0x8C131E2C` (u16) | `0x8C0E4EF4` | `fn_8c0e5198` |
| 4 | `0x8C131E2E` (u8) | `0x8C0E5912` | `fn_8c0e58e0` |
| 4 | `0x8C131E2C` (u16) | `0x8C0A79CA` | `fn_8c0a38ca` |

El lector principal, `fn_8c0e5198`, se llama desde `fn_8c0e4e98` una vez por
frame y devuelve 0..4 según el reloj:

| reloj | retorno |
|---:|---:|
| ≥ 50 | 0 |
| ≥ 40 | 1 |
| ≥ 30 | 2 |
| ≥ 20 | 3 |
| < 20 | 4 |

Es consistente con el color/urgencia del reloj en el HUD. La actualización y
el reset a 99 están en `fn_8c0a7c6e`: lee `0x8C131E2C`, lo limita a 99 y
espeja a `0x8C27CB78`/`0x8C27CB7E`.

## Update y timeover (`fn_8c0a7964`)

En `0x8C0A7C48..7CF6`:

1. Si el flag de debug `Time Stop` (`0x8C35AB38 & 0x10`) está puesto, se salta
   todo el decremento.
2. `0x8C27CB7A--`; si queda negativo, se recarga desde `0x8C27CB7C`.
3. `0x8C27CB78--`; si es > 99 se clampea a 99 (inicialización).
4. Si `0x8C27CB78 < 0`: `0x8C35BF24 |= 0x00040000` (**timeover**) y
   `0x8C27CB78 = 0`.
5. Copia `0x8C27CB78` a `0x8C131E2C`.
6. Compara `0x8C27CB7E` con `0x8C27CB78`; si difieren y el reloj es ≤ 10,
   escribe flags `0x10`/`0x20` en `actor+184` (aviso de tiempo bajo).

Esto explica el reset a 99 observado en los keyframes y da la dirección exacta
del bit de timeover.

Downstream: `fn_8c0cb596` lee el bit `0x00040000`, pone `0x00010000` en
`0x8C35BF24` y llama `fn_8c0a2060(295, 0)`. Esa función es un state machine
grande; la política de ganador/derrota no está identificada todavía.

## Reproducción

```sh
python3 - <<'PY'
import glob,re
for p in sorted(glob.glob('artifacts/arcade-runs/*/keyframe-*.ram')):
    fr=int(re.search(r'keyframe-(\d+)',p).group(1))
    with open(p,'rb') as f:
        vals=[]
        for a in (0x131E2C,0x27CB78,0x27CB7E,0x27CB90):
            f.seek(a & 0xFFFFFF); vals.append(f.read(1)[0])
    print(fr, vals)
PY
```
