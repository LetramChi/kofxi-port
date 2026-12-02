# Salud del host y seguridad de compilación (15-nov-2026)

## Hallazgos

La telemetría local ayuda a acotar, pero no a explicar, el reinicio del 14-nov. El informe del journal registra que el firmware señaló `hardware watchdog timer expired` a las 21:29 UTC. La muestra del logger inmediatamente anterior (21:27) no presenta presión aguda: CPU 7.25%, carga 1.24, 3,910 MiB disponibles, 1,187 MiB de swap usados, CPU 51 °C, NVMe 44 °C, SATA 38 °C y GPU 51 °C. Ethernet estaba arriba y ambos pings respondían. La fila de 21:29:40 ya pertenece al arranque nuevo (uptime 26 s); muestra CPU 98.65%, 6,660 MiB disponibles, cero swap y CPU/GPU a 59 °C. A las 21:30:44 Ethernet ya estaba arriba. La muestra es por minuto: no descarta un pico breve ni identifica qué dejó de alimentar el watchdog.

El kernel conserva dos OOM anteriores, el 6-nov a las 16:56 y 17:13 UTC: el límite de un memory cgroup mató `kof_runtime_sdl`, con RSS anónimo de aproximadamente 1,566 MiB y memoria virtual de 3,965 MiB. Son evidencia de OOM de ese proceso en esas horas, no evidencia de que causara el reinicio del 14-nov. El informe del journal del reinicio no encontró OOM, trip térmico ni panic en el journal del arranque anterior. No se puede atribuir el reset a RAM o temperatura con los datos visibles.

El logger vuelve a mostrar actividad ligera entre 00:11 y 00:26 del 15-nov: aproximadamente 4.0–4.2 GiB disponibles, CPU baja y temperaturas de CPU/NVMe/GPU por debajo de 60 °C. SMART informó PASS para NVMe y SATA a las 00:32:57; esto no descarta fallos intermitentes. La lectura de espacio a las 00:44 muestra `/media/sda1` con 6.3 GiB libres y `/var/lib/docker` con 7.0 GiB libres, ambos al 99%; Docker había reportado 8.9 GiB libres a las 00:33. La causa de esa caída de espacio no está identificada.

## Decisión

No compilar ni crear un builder en este host por ahora. Sigue sin haber toolchain C++ nativo; los dos volúmenes que contendrían proyecto y estado Docker están al 99%, el espacio del runtime `/` está agotado y el uso de imagen/caché de Docker sigue sin conocerse. Los OOM históricos elevan el riesgo de workloads grandes, aunque no explican el reset reciente. Un límite de memoria del contenedor no limita de forma verificada la creación de imágenes de BuildKit.

## Límites y acciones

- Inspección de solo lectura de `health-2026-11.csv`, `kernel.log`, `watchdog.log`, `smart.log` y `events.log`, además del `df` actual. El logger no tiene muestra durante el reset; la cadencia normal es de un minuto.
- No se lanzó compilación, contenedor, benchmark ni consulta Docker; no se limpió caché ni se alteró watchdog o configuración del host.
- No se conoce el origen del descenso de espacio Docker entre las dos lecturas. No eliminar archivos del usuario para recuperar espacio.
- La captura P1 sigue requiriendo el Mac; el replay posterior es Linux. El trabajo P2 de Flycast es Linux/Windows según la evidencia del plan, pero el paso de implementación/build local sigue aplazado por seguridad.

## Referencias

- [Registro del reset y watchdog (14-nov)](host-restart-journal-check-2026-11-14.md)
- [Recheck de recursos P2 (15-nov, 00:33)](p2-build-safety-recheck-2026-11-15-0033.md)
- Logger local: `/media/ZimaOS-HD/zima-logger/` (fuera del repositorio).
