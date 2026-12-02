# KOF XI (Atomiswave): port nativo, recuperación de código y modding

Este repositorio hace tres cosas con *The King of Fighters XI* en su versión Atomiswave, usando los recursos originales:

1. **Un port nativo** para Windows, Linux y macOS, construido sobre DreamRecomp (traducción automática del ejecutable SH-4).
2. **Recuperación de la lógica del juego como C legible**, función a función, con criterios de aceptación.
3. **Herramientas de modding de ROM** para KOF XI, KOF NeoWave y NGBC: desencriptar, extraer, editar y volver a empaquetar.

Hace falta tu propia copia de la ROM original; el repositorio no la incluye.

## Versión 1.0 para Windows x64

El archivo compilado para jugadores es **KOF_XI_v1.0_Windows_x64.zip**. La guía de preparación y distribución está en [packaging/windows/README.md](packaging/windows/README.md). Para compilar este código y añadir funciones, sigue [BUILD-WINDOWS.md](BUILD-WINDOWS.md).

## Empieza aquí

| Quiero… | Ve a |
|---|---|
| **Jugar o compilar el port** | [`recomp/README.md`](recomp/README.md). Lo corto: `make verify-rom ROMSET_ZIP=/ruta/kofxi.zip` y después `make recomp-play` |
| **Saber cómo va el proyecto** | [Plan maestro](docs/plans/plan-maestro-decomp-port.md), sección 3 (una tabla con el estado de cada paquete) |
| **Saber qué se hace esta semana** | [Lista de la semana](docs/plans/semana-2026-11-16.md) |
| **Modificar archivos de la ROM** | [Herramientas ROM](docs/tools/rom-tools.md). Lo corto: `make unpack`, editar `fs_extracted/` y `make pack` |
| **Ver sprites y animaciones en el navegador** | [`webapp/README.md`](webapp/README.md), con `make webapp-dev` |
| **Trabajar en la decompilación** | [`docs/decomp/README.md`](docs/decomp/README.md) y las [convenciones](decomp/CONVENTIONS.md) |
| **Encontrar un informe, una evidencia o un formato** | [Mapa de la documentación](docs/README.md) |

## Cómo se trabaja aquí

- **El [plan maestro](docs/plans/plan-maestro-decomp-port.md) manda.** Fija el estado, el orden y qué significa «hecho». Si otro documento lo contradice, vale el plan maestro.
- **La [lista de la semana](docs/plans/semana-2026-11-16.md) es lo único que se ejecuta.** Una tarea nueva va al [backlog](docs/plans/backlog.md), salvo que sustituya a un punto de la lista.
- **Las cifras por función salen del [resumen generado del inventario](docs/decomp/kofxi/function_manifest_summary.md),** y las afirmaciones, de informes fechados. Que un test dirigido pase no equivale a aceptar el resultado.
- **Agentes:** leer primero [`AGENTS.md`](AGENTS.md).

## Mapa de carpetas

| Carpeta | Qué hay |
|---|---|
| `engine/` | Motor DreamRecomp con los cambios de KOF XI ya integrados ([UPSTREAM.md](engine/UPSTREAM.md)) |
| `recomp/` | Runtime del port (C++, SDL3/Vulkan), dispositivos, red y la interfaz de Windows |
| `server/kofxi-match/` | Servidor de códigos de partida (Cloudflare Worker) |
| `decomp/` | C recuperado de la BIOS y de KOF XI |
| `src/` | Herramientas ROM en Python (cripto, filesystem G1ROM, LZSS, UNI, PAL…) |
| `scripts/` | Utilidades: replays, comparadores, inventario, capturas |
| `webapp/` | Visor web de sprites y animaciones |
| `tests/` | Tests de Python del repositorio |
| `docs/` | Planes, informes, investigación, formatos y guías ([mapa](docs/README.md)) |
| `artifacts/` | Sesiones grabadas y resultados pequeños versionados |
| `roms/`, `decrypted/`, `fs_extracted/` | Tu ROM y lo que se genera a partir de ella (no se versionan) |

## Requisitos, en breve

- **Herramientas ROM:** Python 3.7+ y nada más (Pillow solo para los gráficos de NeoWave).
- **Port:** toolchain de C/C++, SDL3 y Vulkan. Los pasos por plataforma están en [`recomp/README.md`](recomp/README.md).
- **Webapp:** Python 3.11 o superior, con dependencias propias.

`make help` lista todos los atajos.
