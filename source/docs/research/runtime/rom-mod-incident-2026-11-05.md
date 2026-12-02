# Incidente: el runtime compilaba el ROM modificado (5 noviembre 2026)

El usuario reportó gameplay errático y sospechó del ROM. Tenía razón, pero no
por el "bilinear": el zip de la comunidad que se estaba usando **anula dos
funciones** con stubs. El decomp y el manifiesto siempre fueron del ROM
original; solo el payload del runtime se había regenerado desde la imagen
modificada.

## Cadena de evidencia

| Artefacto | SHA-256 (fmem1) | Qué es |
|---|---|---|
| `roms/ax3201p01.fmem1_original` | `4131ec97…` | ROM original cifrado |
| `roms/kofxi_original.zip` | `4131ec97…` | mismo ROM original cifrado |
| `kofxi_mod.zip` | `716736fa…` | ROM modificado |
| `atomiswave/kofxi.zip` (Flycast) | `716736fa…` | **el mismo modificado** |
| `decrypted/ax3201p01.fmem1.dec` (antes) | `e45be83c…` | imagen descifrada del **mod** |
| manifiesto `binary_sha256` | `6374d8cf…` | imagen descifrada del **original** |
| `decrypted/ax3201p01.fmem1.dec` (restaurado) | `6374d8cf…` | coincide con el manifiesto |

Los dos zips cifrados difieren en **14 bytes**. Flycast, ejecutando el ROM
original, descifra en RAM esos mismos bytes como prólogos reales
(`sts.l pr,@-r15; add #-16,r15; …`). Sustituyendo esos 14 bytes en la imagen
modificada se obtiene un archivo cuyo SHA-256 es exactamente `6374d8cf…`, el
hash que el manifiesto registra desde su creación. Es decir: la reconstrucción
es la imagen original, no una aproximación.

## Qué hacía el mod

| Dirección guest | Original | Mod |
|---|---|---|
| `0x8C07C854` | prólogo de función de 666 B | `mov #1,r0; rts; nop` |
| `0x8C07EE94` | prólogo de función de 262 B | `mov #-1,r0; rts; nop` |
| `0x8C08109C` | `mov.w @r0,r0` | `mov #5,r0` |

Dos funciones quedaban reducidas a devolver una constante, y una tercera
forzaba el valor 5. No es un cambio de filtrado de texturas: es un parche de
comportamiento. En el runtime se veía en el código generado: `fn_8c07ee94:
guest 0x8c07ee94..0x8c07ee9a` (6 bytes) frente al original de 262.

## Corrección

1. Se archivó la evidencia del payload mod en
   `artifacts/incident-rom-mod-2026-11-05/` (imagen `.dec`, payload y hashes).
2. Se restauró `decrypted/ax3201p01.fmem1.dec` a la imagen original
   (`6374d8cf…`), reconstruida desde el ROM original cifrado y validada contra
   el hash del manifiesto.
3. Se regeneró `recomp/games/kofxi/extracted/kofxi_payload.bin`
   (`fba042d3…`) y se reconstruyeron ambos builds.
4. `recomp/scripts/extract_payload.py` ahora **falla** si el `.dec` no es el
   original; `KOFXI_ALLOW_OTHER_ROM=1` permite una prueba aislada a sabiendas.
5. No hizo falta reescribir el manifiesto ni el decomp: su hash ya era el del
   ROM original. Los `mrom` son idénticos en ambos zips, así que
   `fs_extracted/` tampoco cambia.

## Verificación

| Comprobación | Antes (mod) | Ahora (original) |
|---|---|---|
| `fn_8c07ee94` emitida | 6 bytes | 262 bytes |
| Headless attract 6 000 | 5,2× | **4,0×** |
| Headless combate 10 000 | 5,2× | **4,1×** |
| Ventana vsync combate, con audio | 59,94 fps | **59,94 fps** (166,97 s host / 166,83 guest) |
| Muestras de audio descartadas | 3 072–4 096 | 7 168 (0,16 s, ≈0,1 %) |
| Captura frame 9800 | `SUPERCANCEL`, contador 90 | `STAGE 04`, contador 49 |
| Texturas decodificadas (10 000) | 27 773 | 34 748 |
| Accesos sin mapear (attract 6 000) | 3 | 2 |
| Menú F2/P | OK | OK (`clean-menu3.png`) |

El combate limpio se ve coherente y el juego sigue a 59,94 fps con audio. La
caída de "velocidad" (5,2× → 4,0×) es la prueba de que las funciones anuladas
estaban haciendo trabajo real.

## Consecuencias documentales

- Informe de rendimiento, comparación con Flycast, informe del menú y cifras del
  plan maestro **se re-midieron con el ROM original**; los valores anteriores de
  ese mismo día eran del payload mod y quedan como históricos aquí.
- Comparación con Flycast 2.6, misma escena y ventana: recomp **158 MiB /
  0,461 núcleos** frente a **582 MiB / 0,329 núcleos** (antes 163/0,36 y
  570/0,24; Flycast también era más barato con el mod).
- El payload mod no se volverá a compilar mientras la guarda esté puesta.
