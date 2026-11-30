# Trabajo P1 en Windows

Scripts de PowerShell para compilar y grabar P1 en el PC con Windows. Están escritos para ejecutarse desde la raíz del repo; los tres aceptan rutas relativas a esa raíz.

**Estado:** escritos el 16-nov-2026 en un host Linux, **sin ejecutar** (no hay PowerShell ni MSVC allí). La primera ejecución en Windows es la prueba: si algo falla, el mensaje dice qué paso y se corrige en el propio repo.

## Orden

1. `build.ps1`: extrae el payload si falta, configura el preset `windows-x86_64-msvc-release` y compila `kofxi_boot`. Salida: `build\recomp-win\games\kofxi\kofxi_boot.exe`.
2. `record_p1.ps1`: graba una sesión P1 hasta el KO y la pantalla de resultado. **Necesita a una persona** (insertar la moneda y jugar el primer combate). El límite predeterminado es 48.000 frames; al terminar imprime el ancla de crédito.
3. `replay_p1.ps1 -RunDir <carpeta>`: reproduce la sesión sin ventana, para comprobar que es reproducible en este host.

Cómo ejecutar cada uno:

```
powershell -ExecutionPolicy Bypass -File scripts\windows\build.ps1
powershell -ExecutionPolicy Bypass -File scripts\windows\record_p1.ps1
powershell -ExecutionPolicy Bypass -File scripts\windows\replay_p1.ps1 -RunDir artifacts\arcade-runs\win-p1-full-XXXX
```

`record_p1.ps1` admite `-Cheats` (por defecto `time10,cpustop`, el mismo valor que `ARCADE_P1_CHEATS` en el Mac). Para grabar con boost de daño opt-in del lado P1 usa `-Cheats "damage1x8,cpustop"`; `damage1` es el alias x8 y `damage1xN` admite x2..x32. El boost se aplica a las pérdidas observadas de vida de P2 al final de cada frame; no modifica la fórmula retail.

La grabación normal calcula hashes cada frame. Para una sesión exploratoria con menos instrumentación, pasa `-HashEvery 600`; los eventos e inputs siguen grabándose en cada frame, pero solo habrá hash en los frames muestreados. Esto puede aliviar la lentitud causada por el hash, aunque no desactiva el render ni garantiza alcanzar velocidad real. Conserva `-HashEvery 1` para capturas que necesiten hashes completos.

## Reglas

- **Las capturas completas no se commitean.** `artifacts/` está en `.gitignore`; WAV, keyframes y logs grandes quedan locales. Excepción acotada para P1: el fixture mínimo reproducible `tests/data/arcade-p1-damage1x8-20261116/` contiene inputs, metadatos, settings y `expected.json` (≈110 KB) para que la misma sesión pueda viajar mediante Git. No dupliques allí los artefactos de salida.
- **El binario de Windows no es el del Mac.** Es otro ejecutable, con la misma lógica. La comparación entre hosts es el replay y los hashes, no que los binarios sean iguales.
- **Un dueño por punto.** Mientras un host tenga un punto de la [lista de la semana](../../docs/plans/semana-2026-11-16.md), el otro no lo toca. El titular se anota en esa lista.
- **Antes de empezar, `git pull`.** Y antes de commitear, mirar `git status`: no entran `artifacts/`, `build/` ni `King of Fighters XI GDI/`.

## Si algo falla

- `Falta decrypted\ax3201p01.fmem1.dec`: el ROM local no está en el repo. Ponlo en esa ruta (no se versiona).
- La configuración de CMake falla: comprueba que tienes MSVC y Ninja instalados, y que los nombres de preset coinciden con `recomp/CMakePresets.json`.
- `record_p1.ps1` falla con `--require-credit-events`: el binario no tiene los eventos de crédito, probablemente porque se compiló desde un commit anterior. Hacer `git pull` y volver a compilar.
- `record_p1.ps1` crea la sesión a través del runner; no crees previamente la carpeta de salida. El script elige un nombre único para cada grabación.
- Los scripts de Python ya llaman a `python`. Si en tu PC es `py`, pasa `-Python py`.
