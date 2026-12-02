# Ventana interactiva para cerrar A03F y A061 (22-oct-2026)

> Actualización Windows posterior: los dos diferenciales pendientes ya pasaron
> con rutas sintéticas (A03F helper 5/5 RAM; A061 vía 206→207 4/4 RAM).
> [Resultados y límites](a03f-a061-windows-followup-2026-10-22.md).
> El estado de partida y los intentos descritos debajo son históricos;
> encontrar los comandos naturales por pad sigue pendiente.

> Captura humana posterior: [Duck 203 y Gato 210→211→212](manual-duck-gato-capture-2026-10-22.md).
> La atribución histórica de 207 a Duck Dance queda retirada. Hay inputs
> completos de ambos personajes; no hace falta repetir esas pruebas manuales.

> Estado de partida: F4 cerrado. Las 21 hojas del Sec4 están levantadas en C y la
> suite pasa (`RESULT PASS comparisons=22001398 skipped=1`). Quedan dos
> **diferenciales de partida**, no opcodes: **A03F** (rama de llamada) y **A061**
> (entrada natural de la acción 207 de Duck King). Este documento deja preparado
> el modo con ventana para resolverlos a mano y convertir lo que funcione en un
> escenario determinista.

## 1. Por qué una ventana

El arnés headless reproduce frames con precisión, pero los dos casos que quedan
dependen de **entradas situacionales**:

- **Duck Dance** de Duck King: el FAQ lo escribe como `d,d+CDE`; el juego parece
  resolver `C+D+E` como un normal (92/93) o como tag (66) cuando los botones
  llegan desde el guion de frames.
- **LDM** de Gato: `dp+E (perform 3x)`. El primer `dp+E` entra en la **acción
  210** y gasta dos barras; los `dp+E` siguientes durante 210 se ignoran. La
  acción **213** (la que usa A03F) no apareció.

La ventana permite explorar el timing y el contacto con el rival. El conductor también combina los botones guionados en una misma máscara por frame (`versus.cpp`); la simultaneidad por sí sola todavía no explica los intentos fallidos.
El versus interactivo permite eso y deja el rastro en `events.ndjson`.

## 2. Cómo se lanza

Sin `--headless`, `scripts/run_recomp_versus.py` pasa `--window` al boot y activa
`kofxi_versus_interactive`. La ventana abre una pantalla de binding de controles;
ahí se asignan teclas o mando.

```bash
cd /home/tortita/Coding/Github/Side/kofxi_aw_modding

# Duck King, medidor lleno (336), sin acciones guionadas.
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/manual-duck-king.toml \
  --out ~/.cache/manual-duck

# Gato, mismo formato.
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/manual-gato.toml \
  --out ~/.cache/manual-gato
```

Los escenarios `manual-*.toml` **no tienen `[[actions]]`**: el P1 lo mueve el
jugador. El P2 queda quieto. Hay capturas de RAM en 300, 600, 900, 1200 y 1500
frames de pelea para comparar después.

Para ver los overrides C en el momento:

```bash
KOFXI_C_FUNCS=uni_script_a03f \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/manual-gato.toml --out ~/.cache/manual-gato
```

`KOFXI_C_FUNCS` con un nombre deja **solo** ese override en C; sin la variable
entran todos los que están en `default_boot` y los opt-in quedan en guest.

## 3. Qué mirar

El driver escribe `events.ndjson` con una muestra por frame de pelea:

```bash
tail -f ~/.cache/manual-duck/out/events.ndjson |
  jq -c 'select(.kind=="sample") |
    {f:.fight_frame, a:.players[0].actionID, m:.players[0].meter,
     h:.players[1].health, i:.players[0].held}'
```

- `players[0].actionID` es la acción real del P1. **207** es el objetivo de A061;
  **213** el de A03F; **204** el LDM de Kensou.
- `players[0].held` es la máscara de botones del P1 en las muestras de versus (activo alto). `input_p1` pertenece a los eventos `frame` de arcade:

  | bit | control | bit | control |
  |---:|---|---:|---|
  | 0 | `c` = E | 9 | `y` = HK |
  | 1 | `b` = HP | 10 | `x` = LK |
  | 2 | `a` = LP | 3 | start |
  | 4 | up | 5 | down |
  | 6 | left | 7 | right |

  Las direcciones van en los bits 4–7; no hace falta el joystick analógico.
- Con `KOFXI_C_FUNCS=uni_script_a061` (o `a03f`), `stderr.txt` registra cada
  entrada al override (`kofxi C override entered: ...`).

## 4. Lo que ya se midió

### Kensou 204 (A093) — cerrado

La acción 204 es el **LDM de Kensou**, `qcb,hcf+E` (Seigan Rairyu). La secuencia

```text
down, down+left, left, right, down, down+right, right, right+E
```

selecciona 204; A093 corrió **31 veces** y las **3/3 capturas** son idénticas.
Está en `default_boot`. Escenario: `recomp/scenarios/a093-kensou-ldm.toml`.
Commit `14445d1`.

### Gato 210/213 (A03F) — pendiente

Actualización Windows: con acercamiento y contacto se observó la cadena natural
210 → 211 → 212; 213 sigue sin aparecer. Ver
[medición de contacto](gato-ldm-contact-windows-2026-10-22.md) y el escenario
`gato-ldm-contact-chain.toml`. Los intentos descritos debajo son antecedentes.

`dp+E` una vez entra en **210** y gasta dos barras. Repetir `dp+E` a los 8–40
frames, durante 210, no encadena nada: el segundo intento cae en 160 (E normal).
La acción **213** contiene `A03F`, `A029`, `A042` (`object+0x438 |= 4`), un
hitbox `A01C(65535,1,0)`, `A001(6)` y un wait `A01A(0,1)`.
**Corrección al revisar el SH-4:** A03F comprueba `0x02` (bit 1), mientras
A042 enciende `0x04` (bit 2). No son la misma puerta. Se retira la hipótesis
de que A03F necesite una ejecución anterior de A042. El override ahora registra
`cycles=39 branch=helper` o `cycles=12 branch=skip` para comprobar la rama real.
La cadena natural observada alcanza 212; todavía no se identificó la entrada a
213 y debe revisarse la atribución anterior de «solo salto» en el caso forzado.

### Duck King 207 (A061) — pendiente

La acción 207 pide las animaciones 180/181, hace `A060` (bit 19 de
`object+0x270`), un wait `A01A(65535,2)`, `A061` (limpia el bit 19), un hitbox y
un segundo wait. Forzada, se queda en el primer wait; parece una **postura**
(Duck Dance) que espera una entrada, hipótesis todavía no demostrada. El FAQ da `d,d+CDE`; las variantes
guionadas dieron 92 (LK de pie), 93 (LK agachado), 66 (tag) o 160 (E), nunca 207.
La revisión estática también encuentra `A006(207)` y `A007(207)` en la acción
206: hay una ruta candidata desde esa acción que debe medirse antes de
atribuir 207 a Duck Dance. A01A consulta la terminación y el contador del
estado de animación; no se ha demostrado que espere un botón.

## 5. Cómo convertir una sesión manual en escenario

`events.ndjson` guarda `players[0].held` por muestra y `fight_frame`. Es la máscara enviada al pad en ese frame; la reacción del juego puede observarse en una muestra posterior. Cuando una secuencia
funcione:

1. Localizar el frame de la acción objetivo (`players[0].actionID`).
2. Copiar los `players[0].held` de los ~30 frames anteriores.
3. Agrupar frames consecutivos con el mismo `players[0].held` en `[[actions]]` con
   `at` relativo al inicio de pelea, `frames` y la lista de botones.
4. Repetir en headless con `KOFXI_C_FUNCS=none` y con el override, y comparar
   las capturas de RAM completa.

El versus no escribe `inputs.csv` (eso es solo el driver de arcade); el rastro
está en `events.ndjson`.

## 6. Si hay Flycast y el original de DC

Una ventana también permite abrir Flycast con el CDI/ROM y comparar el original
lado a lado: mismos comandos, mismas animaciones, y identificar si 207 es Duck
Dance y si 213 es un contador o el final del LDM. Eso desbloquearía además los
frentes de “original” que siguen parados por falta de emulador.

## 7. Estado y commits

- `ff22e83` — A02F/A022/A078 y cierre de las 21 hojas.
- `14445d1` — A093 con el LDM de Kensou.
- Este documento y los escenarios `manual-*.toml` van en el commit siguiente.

No hay cambios pendientes en el código del recomp: el árbol queda limpio y el
siguiente paso es puramente de medida en ventana.

## 8. Revisión estática al retomar (22-oct-2026)

El FAQ local `faq_kofxi_ps2.txt`, apartado de Gato, nota 16 de Tenryuu Retsu
Kiba (líneas 1434–1443), indica que las entradas siguientes no se pueden hacer
si el movimiento falla por completo. Esto añade una condición concreta al
experimento: antes de variar el intervalo entre `dp+E`, acercar al rival y
comprobar contacto del primer tramo mediante salud/guardia y acciones de ambos
jugadores. Probar después el segundo y tercer comando sobre esa ejecución.
El FAQ corresponde a PS2: esta condición sigue pendiente de confirmación en
el runtime Atomiswave; no demuestra todavía por qué fallaron los intentos previos.

La revisión de `recomp/devices/versus.cpp` (`sample` y combinación de acciones)
y `scripts/run_recomp_versus.py` (`BITS`) confirma que las acciones guionadas
combinan botones por bits en un mismo frame. Por tanto, una supuesta falta de
simultaneidad no está demostrada como causa de Duck King. Para `C+D+E`, la
máscara de botones es `b+y+c` (HP+HK+E), valor 515, o 547 con `down`.
Sigue pendiente medir la aceptación del comando y la salida natural del wait.

Se corrigieron arriba los ejemplos de extracción: versus publica la máscara
en `players[0].held`, no en `input_p1`. No se ejecutaron nuevas partidas ni
se cerraron los diferenciales A03F/A061 en esta revisión.
## 9. Windows local: build actualizada (22-oct-2026)

Compilada sobre `5cbe8c1` con MSVC 19.44, Release, intérprete de desarrollo,
renderer Vulkan y audio SDL3 habilitados. Ambos targets terminaron con código 0:

- `build/recomp-win-window/games/kofxi/kofxi_boot.exe`
- `build/recomp-win-window/kofxi_render_capture.exe`

Ajustes necesarios: `NULL` en lugar de `nullptr` en la instrumentación C de
`uni.c`; inclusión de `uni.h` con enlace C en `uni_probe.cpp`; añadir al PATH
de la consola de compilación el SDK `10.0.26100.0/x64` para localizar `rc.exe`.
No se ejecutaron partidas ni suites de pruebas en esta compilación.

Desde Developer Command Prompt x64 de VS, en la raíz del checkout:

```bat
set "PATH=C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64;C:\Program Files\Git\usr\bin;%PATH%"
"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build build/recomp-win-window --target kofxi_boot kofxi_render_capture --parallel 4
```

Para iniciar Gato desde PowerShell en la raíz (el PATH vale solo para esa sesión):

```powershell
$env:PATH = "$PWD\tools\window-sdk\SDL3\bin;$env:PATH"
$env:KOFXI_C_FUNCS = 'none'
& .\tools\window-sdk\python312\python.exe .\scripts\run_recomp_versus.py --binary .\build\recomp-win-window\games\kofxi\kofxi_boot.exe --scenario .\recomp\scenarios\manual-gato.toml --out .\artifacts\versus\manual-gato-windows-01
```

Para Duck King cambiar el escenario a `manual-duck-king.toml` y usar otro
`--out`. Empezar con baseline guest (`none`); una vez encontrada la entrada,
reproducir la misma secuencia en ambas variantes y comprobar que la hoja
objetivo se ejecuta antes de comparar RAM. Los binarios anteriores de
`build/recomp-win` no se actualizaron en esta compilación.

### Distribución de SDL3 en Windows

La build copia ahora la DLL de la instalación SDL3 configurada junto a
kofxi_boot.exe y kofxi_render_capture.exe. Ya no hace falta agregar SDL3
al PATH para ejecutar esos binarios. No copiar SDL3.dll desde sitios externos:
se usa tools/window-sdk/SDL3/bin/SDL3.dll, la misma versión de la build.
