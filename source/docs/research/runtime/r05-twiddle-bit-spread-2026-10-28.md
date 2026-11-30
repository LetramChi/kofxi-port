# R05 E4 — bit spreading en `twiddle_index` (0064, retirado) — 28-oct-2026

## Resultado

El perfil post-`0061` ubicó muestras de `decode_texture` en el bucle que
calcula `twiddle_index` por texel: la lógica original intercalaba bits con
iteraciones, shifts y ramas. Se probó sustituirla para dimensiones potencia de
dos por bit spreading (Morton) más la cola de bits de la dimensión mayor; se
conservó el bucle original como fallback para dimensiones no potencia de dos.

La fórmula se comprobó contra el algoritmo original en **85 243 coordenadas
válidas** de texturas potencia de dos hasta 512×512, cuadradas y rectangulares:
0 diferencias. El parche compiló y el staging canónico reprodujo 30/30 archivos.
`kofxi.devices`, `kofxi.texture_cache` y `kofxi.resume`: **3/3 PASS**.

Pareja intercalada de dos binarios congelados, B-A-B-A, replay de 5 200 frames:

| Bloque | Binario | Host (s) | Guest/Host | p50 (ms) | p95 (ms) | > plazo guest |
|---|---|---:|---:|---:|---:|---:|
| B1 | `69010e59…` (solo `0061`) | 110,147 | 0,7875 | 20,652 | 26,462 | 4 936 / 5 199 |
| A1 | `1c9d6761…` (`0061`+`0064`) | 109,578 | 0,7916 | 20,849 | 24,756 | 4 983 / 5 199 |
| B2 | `69010e59…` | 103,749 | 0,8360 | 19,470 | 23,102 | 4 891 / 5 199 |
| A2 | `1c9d6761…` | 100,634 | 0,8619 | 19,257 | 22,606 | 4 888 / 5 199 |

Las diferencias pareadas A−B son **−0,569 s** y **−3,115 s**. Las medias son
106,948 s (B) y 105,106 s (A), una reducción aparente de **1,72 %**. Sin embargo,
la dispersión intra-brazo de esta pareja fue **5,98 % (B)** y **8,51 % (A)**,
superior tanto al efecto como a las dispersiones de control (3,40 % headless;
1,45 % en pareja con ventana). **No se separa del ruido y no supera la puerta.**

**Decisión: retirar `0064` y conservar el algoritmo existente.** No se acepta
una optimización por una tendencia favorable de dos pares cuya propia dispersión
es varias veces mayor. La pareja no demuestra una regresión ni una mejora
causal. No cambia el inventario de funciones; R05 permanece abierto.

## Fidelidad y receta

- `events.ndjson`, `replay-audio.wav` y `console-flash-final.bin` fueron
  byte-idénticos en los cuatro bloques: SHA-256 respectivos
  `5bbbb58037edef138b55483fc511c46ae55aaf4cdf81638c898e28a591143676`,
  `2f71a8df5a5a57ba14d4bc825cbcb80144735a87f0b4c32c054caacc00b15fa3` y
  `4f3d39563cc3eb1ea515777251782dd880d1b0882e989d42303103c3db50e63a`.
- Replay fuente `artifacts/freeplay-windows/20261027T040623.410322Z`, 5 200
  frames, RTC seed 1. Ventana Immediate + linear, `scale=1`, `--smooth-present`,
  audio, `--host-frame-times`, `KOFXI_C_FUNCS=none`.
- Binarios: B `kofxi_boot_before0064.exe`, SHA-256
  `69010e59762748da2be31c099cf5e5f7d2d41dc725225f0668b8418409bfdf48`; A
  `kofxi_boot_0064.exe`, SHA-256
  `1c9d67618d1afd45514c564764162a612450f64d41a262fae3f5f59d1a6e07af`.
- Perfil previo: `artifacts/arcade-runs/r05-post-0061-profile-01`; corridas:
  `artifacts/performance/r05-twiddle-20261028-ab-{B1,A1,B2,A2}`.
- Equivalencia de render: `artifacts/performance/r05-twiddle-20261028-equiv-{B,A}`;
  **4 881/4 881** huellas offscreen idénticas, 0 diferencias, SHA-256
  `1bf03f2cf2d54d367bab0d00ab02daf7d0dc42d63cd6b88cce857bf2d5b38596`.

## Límites

El recorrido de fórmula cubrió dimensiones potencia de dos hasta 512; para las
demás dimensiones el parche conservaba el algoritmo general. La medición cubre
un tramo libre y una máquina, no combate ni aceptación fullspeed. La dispersión
ambiental elevada impide atribuir causalmente el cambio observado. La igualdad
de fingerprints es una regresión visual del renderer, no una comparación de
imágenes exportadas ni prueba independiente de PVR.
