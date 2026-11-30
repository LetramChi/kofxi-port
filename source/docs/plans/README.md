# Planes: qué seguir y qué actualizar

**Fuente de verdad para la hoja de ruta de KOF XI:**
[plan maestro de decompilación y portabilidad](plan-maestro-decomp-port.md).

Leerlo al retomar. Actualizar su estado vigente y lotes al cerrar trabajo,
identificar bloqueos o cambiar prioridades; enlazar evidencia y límites.
No acumular nuevas instrucciones sobre estados contradictorios.

**Estructura desde el 2026-11-13:** el maestro es corto (objetivo, dos vías P/C,
tabla de paquetes, contrato de aceptación). El detalle de cada paquete vive en
[packages/](packages/); lo fechado va a informes y se enlaza con una línea en
[CHANGELOG.md](CHANGELOG.md). El maestro anterior (R01–R05, F0–F9) está en
[el archivo](../archive/plan-maestro-decomp-port-historico-2026-11-13.md).


- **Planes especializados:** CPU/fullspeed, UNI, validación, recompilación,
  plataformas y PS2 aportan contratos y recetas. Su orden global lo fija el maestro.
- La investigación de excepciones C++/SEH de Windows es un subplan de R05,
  [cerrado con puerta no superada](plan-investigacion-excepciones-cpp-windows.md)
  (27-oct-2026); no presupone que el profiler haya confirmado un hotspot. Evidencia
  en la [medición](../research/runtime/cpp-seh-exception-cost-measurement-2026-10-27.md).
- Los [frentes medidos de R05](plan-r05-hotspots-windows-2026-10-27.md) (27-oct-2026,
  ampliados con el frente E el 28-oct)
  detallan cinco investigaciones sobre los hotspots del perfil
  (`write32`, `decode_texture`, rutinas kernel `0x8C03C6E4`/`0x8C022EE8`, ARM7/DSP
  y el store directo a RAM del código emitido);
  el frente A (`write32`) y el frente B (`decode_texture`) cerraron con evidencia
  negativa, el frente C (rutinas kernel) cerró con contrato documentado y sin
  sobrescribir ejecución, el frente D (ARM7/DSP) cerró con evidencia (espera
  cooperativa del guest y modelado obligatorio de audio, sin optimización
  conservable), y el frente E (stores directos a RAM, parche `0061`) se **aceptó**
  con una pareja intercalada B-A-B-A: −7,9 % de tiempo host con eventos/WAV/flash
  byte-idénticos ([informe](../research/runtime/r05-fast-ram-writes-2026-10-28.md)).
  Dos extensiones del mismo frente se ensayaron y **retiraron** por efecto dentro
  de la variación (8/16 bits, `0062`; escaneo de VRAM a páginas vivas, `0063`,
  −1,3 % pareado con fidelidad intacta pero bajo la dispersión control). Un
  experimento de bit spreading en `twiddle_index` (`0064`) también se retiró:
  efecto aparente −1,72 %, menor que su dispersión intra-pareja (hasta 8,51 %);
  [informe](../research/runtime/r05-twiddle-bit-spread-2026-10-28.md).
  Los cinco frentes quedan ejecutados; no cambian el orden
  R01–R05 y R05 sigue abierto (0,87× real).
- El [subplan de secciones abiertas de UNI](plan-uni-secciones-abiertas.md)
  incluye un corte estático del 28-oct-2026 que corrige el universo de despacho:
  hay **tres** tablas (`0x8C12A7E0`/`0x8C12A820`/`0x8C12A850`) y **33** destinos
  únicos, no «dos tablas / 29». C/D y E/F se despachan por `0x8C12A820`, no por
  los nibbles de `xflags`. Una traza ampliada (33 destinos instrumentados) deja
  **17/33 observados**: los extras' `0x8C084DC0`/`0x8C084DDA` se ejecutan y
  `0x8C084DF4`/`0x8C084E0E` siguen en cero, sin cuerpo C los cuatro. Los seis
  destinos con cuerpo y corpus (noop extras/0 y cinco primary) quedaron además
  registrados opt-in y **aceptados** (entradas > 0, equivalencia byte-idéntica).
  Evidencia:
  [alcanzabilidad del despacho extra](../research/runtime/r03-uni-dispatch-reachability-2026-10-28.md)
  y [lote opt-in observado](../research/runtime/r03-uni-observed-optin-2026-10-28.md).
- **Históricos y backlogs:** conservar hallazgos y contexto, pero comprobar cada
  pendiente contra el maestro y el código antes de reabrirlo. Esto incluye
  el [maestro histórico](../archive/plan-maestro-decomp-port-historico-2026-10-23.md),
  los cortes `estado-plan-*` en [el archivo](../archive/README.md)
  y los «siguientes pasos» de sesiones antiguas.
- **Planes de herramientas/modding:** mantienen su alcance específico; no
  sustituyen ni amplían automáticamente el alcance del port AW.

El [resumen del manifiesto](../decomp/kofxi/function_manifest_summary.md) aporta
las cifras por función; `docs/research/` y `docs/reports/` conservan la evidencia.
La autoridad del plan sobre prioridades no convierte hipótesis en hechos ni
suplanta los contratos técnicos verificados.
