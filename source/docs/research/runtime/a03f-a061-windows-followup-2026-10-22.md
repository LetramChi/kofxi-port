# A03F/A061: revisión de puertas y ruta 206→207 en Windows

## Base y método

Continúa la [medición de Gato](gato-ldm-contact-windows-2026-10-22.md) sin
depender de REA/Ghidra. Se usaron los UNI locales, `uni.c`, desensamblado
Capstone del ejecutable descifrado y el arnés versus con MSVC.

Las parejas de comparación usan el mismo ejecutable SHA-256
`40240118508ecb81465d29050e0a79170f925530c06b5637ec2475d2b1ec4381`, seed 1,
el mismo escenario nativo y flash inicial aislado. Una variante selecciona
`KOFXI_C_FUNCS=none`; la otra solo el override objetivo. La nueva build añade
un log de rama a A03F; no altera su lógica ni el coste de ciclos.

## A03F: corregir la hipótesis antes de buscar otra entrada

El original en `0x8C099E46` ejecuta `tst #2,r0`; `bt` omite el helper si
`byte[object+0x438] & 0x02` es cero. A042 modifica 0x04, otra máscara.
La nota anterior que exigía una ejecución previa de A042 confundía las dos
puertas. El C ya implementaba la máscara correcta; se corrigieron comentarios
y la interpretación documental, sin cambiar el handler.

El helper `0x8C0A4B3C` alterna 0x02 en byte `object+0x8C` y limpia 0x01 en
u32 `object+0x48C`. La rama consume 39 ciclos; el salto, 12. El log de A03F
expone ahora ambos valores y `branch=helper|skip`. No usar una muestra de RAM
antes/después de la acción como prueba del valor exacto al entrar al handler.

Escenario reproducible: `recomp/scenarios/a03f-gato-forced-213.toml`. Solicita
213 por `actor+0xF4` en frame 150; no equivale a ejecutar un comando natural.
Pareja: `artifacts/versus/gato-forced-213-windows/{guest-01,c-01}`.

**Resultado A03F:** ambas corridas completas, ready 6089, una entrada con
`cycles=39 branch=helper`, y **5/5 capturas de 16 MiB idénticas byte a byte**
en frames 140, 160, 200, 300 y 450. Coinciden binario, escenario nativo y
flash inicial. Resumen versionado:
[a03f-windows-differential-2026-10-22.json](a03f-windows-differential-2026-10-22.json).
El caso forzado sí cubre la rama del helper; se retira la conclusión anterior
de que hacía falta una segunda entrada a 213. No identifica su comando natural.

## A061: dejar que el juego prepare la entrada a 207

El UNI de Duck King (`0020_0008.UNI`), Sec5 acción 206 → Sec4 entrada 132,
incluye `A006(207)` y `A007(207)`. Esos handlers colocan 207 en `actor+0x418`
y `actor+0x41A`, habilitando las máscaras 0x04/0x08 de `actor+0x410`.
La acción 207 → entrada 133 contiene A060, A01A(65535,2), A028 y A061.

La primera corrida `artifacts/versus/duck-206-windows/guest-01` solicita
**206** en frame 150, después de acercarse con `right` durante 20..71:

| Frame | Acción P1 | Salud P2 |
|---:|---:|---:|
| 151 | 206 | 112 |
| 222 | 207 | 104 |
| 335 | 0 | 76 |

El escenario no solicita 207: esa transición la hace el juego. La entrada a
206 sigue siendo sintética. En captura 240, `actor+0x270=0x00080880` contiene
el bit 19 de A060; en 330 vale 0. La nueva pareja con log de A061 permite
atribuir su ejecución y comparar RAM, sin inferirla solo desde ese bit.

Escenario: `recomp/scenarios/a061-duck-king-via-206.toml`. Pareja con la nueva
build: `artifacts/versus/duck-206-windows/{guest-02,c-02}`. Capturas completas
de 16 MiB en frames 140, 180, 240 y 330.

**Resultado A061:** ambas corridas completas, ready 6091, 42 entradas al
override, y **4/4 capturas de 16 MiB idénticas byte a byte**, cero diferencias.
Coinciden binario, escenario nativo y flash inicial. Resumen versionado con
hashes: [a061-windows-differential-2026-10-22.json](a061-windows-differential-2026-10-22.json).
Esto cierra el diferencial pendiente para esta ruta sintética; no identifica
todavía el comando natural de 206.

## Límites de la interpretación

No se ha demostrado que 207 sea Duck Dance. A01A comprueba una condición del
estado de animación y su contador; su bloqueo no demuestra que espere una
entrada del jugador. La ruta 206→207 evita depender de aquella atribución.
El diferencial C contra SH-4 dentro del recomp no es equivalencia con Flycast
ni con hardware original. Quedan pendientes las entradas naturales por pad y,
para Gato, la relación exacta de 213 con las acciones del personaje.
