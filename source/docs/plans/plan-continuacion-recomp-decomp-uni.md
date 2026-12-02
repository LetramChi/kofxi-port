# Plan de continuación: recompilación, decompilación y archivos UNI

> Continuación histórica/temática. La fuente de verdad a seguir y actualizar
> para estado, orden de trabajo y aceptación es el
> [plan maestro](plan-maestro-decomp-port.md). Sus lotes vigentes prevalecen
> sobre los siguientes pasos y cifras de este corte anterior.

## Objetivo

Avanzar el proyecto en tres frentes coordinados: mantener una integración reproducible de `dream-recomp`, mejorar la experiencia de juego (velocidad, audio y dos jugadores), y usar la ejecución nativa para entender los archivos UNI y convertir hallazgos en decompilación semántica. El save con personajes desbloqueados se ofrecerá como preset opcional.

## Estado de partida

- `third_party/dream-recomp` es un submódulo fijado a un commit concreto. La integración específica de KOF XI vive en `recomp/`; CMake prepara y modifica una copia bajo `build/recomp/boot_tree`, sin editar el submódulo.
- El binario recompilado ejecuta el juego, pero el C++ generado por recompilación estática sigue representando instrucciones SH-4 y llamadas dinámicas. No equivale todavía a una decompilación semántica del juego.
- El proyecto mantiene una decompilación manual con funciones verificadas; consultar `docs/decomp/README.md` como cifra de referencia y actualizarla conforme se incorporen funciones.
- La última captura de rendimiento disponible fue aproximadamente 0,54× tiempo real. Esa ejecución usó `--no-audio`, así que no mide la salida de audio del host.
- El pad del segundo jugador se puede accionar con eventos de entrada automatizados; falta completar el uso de un segundo control físico.
- El test menu ya permitió guardar región e idioma en flash. También se verificó visualmente un save con personajes desbloqueados.

## Decisiones y límites

1. Mantener `dream-recomp` como submódulo fijado. El trabajo específico del juego permanece en `recomp/`; proponer cambios upstream solo cuando sean mejoras genéricas reutilizables. Documentar la revisión/licencia del submódulo y las instrucciones de instalación sin incluir datos del juego.
2. Distribuir el save desbloqueado de forma explícita y opcional, separado del save activo escribible. No incluir ROM, BIOS ni datos de juego en el preset. Añadir procedencia y SHA-256 del archivo para identificarlo.
3. Una instalación nueva debe poder elegir el preset desbloqueado (por ejemplo, `make recomp-play-unlocked` o una variable equivalente), mientras que este checkout conserva su save local actual. Nunca reemplazar automáticamente un save existente.
4. Mantener separado el código generado por recompilación estática de la decompilación manual legible. Validar las funciones decompiladas mediante evidencia de ejecución y desensamblado.
5. Usar Flycast como referencia comparativa cuando una diferencia de comportamiento necesite aislarse; el flujo principal de observación será el recompilado nativo.

## Línea A: integración y presets

### A1. Integración reproducible

- [ ] Registrar el commit exacto del submódulo y los pasos para inicializarlo/compilarlo en `recomp/README.md`.
- [ ] Mantener los parches de KOF XI en `recomp/patches/` y comprobar que CMake los aplica solo a la copia de build.
- [ ] Documentar qué cambios son integración local y qué cambios genéricos convendría proponer al proyecto upstream.
- [ ] Fijar una versión/configuración conocida de compilación para que las comparaciones de rendimiento sean repetibles.

### A2. Save opcional desbloqueado

- [ ] Mantener el preset en `recomp/defaults/` con un README que indique su origen, contenido y SHA-256.
- [ ] Añadir un comando o variable explícita para iniciar con el preset desbloqueado.
- [ ] Al usar el preset, copiarlo al archivo de save activo solo si este todavía no existe; si existe, detenerse con una instrucción clara para elegir otra ruta o respaldar el save. No sobrescribirlo silenciosamente.
- [ ] Mantener disponible la opción de iniciar con un save limpio y dejar claro cómo cambiar de preset.
- [ ] Verificar que el preset se carga desde una copia activa y que el juego puede modificar esa copia sin alterar el archivo distribuido.

**Salida de esta línea:** un checkout nuevo puede elegir save limpio o desbloqueado, y cada opción conserva sus datos de manera independiente.

## Línea B: rendimiento, audio y dos jugadores

### B1. Medición base

- [ ] Crear una receta de benchmark repetible con la misma escena, duración, RTC, build y entradas; guardar frames de juego, tiempo host y opciones de ejecución.
- [ ] Medir por separado con audio desactivado y activado. Confirmar que AICA produce muestras no nulas y que el dispositivo de audio del host las reproduce.
- [ ] Obtener un perfil de CPU antes de optimizar: intérprete/traducción SH-4, fallbacks dinámicos, renderizado y audio.
- [ ] Registrar el número y coste de los fallbacks en la misma ventana de benchmark; el conteo de llamadas por sí solo no es una medida de tiempo.

### B2. Eliminar cuellos de botella

- [ ] Priorizar las funciones dinámicas más frecuentes según tiempo de CPU, empezando por las rutinas observadas alrededor de `0x8C0645xx–0x8C0647xx` y `0x8C0A9D9C`, si el perfil confirma que son relevantes.
- [ ] Mejorar descubrimiento/traducción o añadir funciones adicionales con límites verificados y cobertura; conservar un modo intérprete útil para contrastar resultados.
- [ ] Revisar el pipeline de vídeo solo después de separar el coste de CPU del coste de presentación.
- [ ] Repetir el benchmark tras cada cambio y anotar velocidad y cualquier regresión funcional.

### B3. Audio e input de dos jugadores

- [ ] Trazar el camino de audio desde registros SH-4/AICA y DMA hasta el mezclador y el dispositivo del host; identificar por qué ejecuciones previas mostraron cero key-ons o muestras no nulas.
- [ ] Validar sonido en una escena real con audio habilitado, distinguiendo silencio del juego de fallo del backend.
- [ ] Completar enumeración, asignación y lectura de controles Maple para jugador 1 y jugador 2 en puertos A/B.
- [ ] Verificar movimiento y botones de ambos jugadores durante una partida, además de coin, test y service.

**Salida de esta línea:** una escena de juego sostenida cerca de tiempo real con audio audible y dos controles físicos funcionales, respaldada por mediciones comparables.

## Línea C: archivos UNI y decompilación semántica

### C1. Convertir la ejecución nativa en evidencia

- [ ] Habilitar `KOFXI_CART_TRACE` para registrar lecturas MROM, bancos y DMA durante arranque, selección de personaje y combate.
- [ ] Correlacionar offsets y tamaños registrados con los inventarios UNI existentes y ampliar el mapa de consumidores. Reutilizar `scripts/audit_uni_structure.py`, `scripts/map_uni_consumers.py`, `scripts/disassemble_uni_scripts.py` y `scripts/export_uni_mapped.py`.
- [ ] Tomar capturas breves y reproducibles de cada pantalla/acción, conservando log, frame y estado de entrada junto a los dumps.
- [ ] Estudiar primero las rutas conocidas del selector (`0x8C0CD84C`), dispatcher (`0x8C0CD9C4`) y decodificador (`0x8C0EC3DC`), confirmándolas con llamadas y buffers observados en runtime.

### C2. Seguir los datos hasta el comportamiento

- [ ] Localizar buffers destino a partir de los DMA y escrituras observadas; añadir watchpoints de lectura acotados si la infraestructura actual no registra lecturas de guest.
- [ ] Comparar los bytes cargados con los archivos exportados y anotar cabeceras, compresión, tablas, referencias y formatos de script.
- [ ] Reproducir una sola acción (por ejemplo, cargar una animación o cambiar de personaje) y registrar qué recurso y función la consumen.
- [ ] Actualizar las notas de investigación con hipótesis, evidencia confirmada y preguntas pendientes; no etiquetar una interpretación como formato definitivo hasta validarla con varias muestras.

### C3. Promover hallazgos a decompilación

- [ ] Elegir funciones pequeñas y relevantes, documentar dirección, convención, argumentos, efectos y llamadas antes de escribir C legible.
- [ ] Contrastar el desensamblado SH-4 con la ejecución nativa y, cuando ayude, con una segunda fuente de referencia como Flycast o la versión PS2.
- [ ] Añadir pruebas de equivalencia o escenarios reproducibles para cada función sustituida, sin retirar la implementación anterior hasta confirmar equivalencia.
- [ ] Actualizar el índice y porcentaje de funciones verificadas en `docs/decomp/README.md`.

**Salida de esta línea:** un mapa reproducible de recursos UNI hacia cargadores/consumidores y una serie de funciones documentadas con comportamiento confirmado.

## Orden de trabajo sugerido

1. Cerrar la distribución segura del preset opcional y documentar el setup del submódulo.
2. Capturar una medición base limpia con audio apagado/encendido y generar perfiles de CPU.
3. Corregir audio y soporte de segundo control guiándose por esas trazas.
4. Seguir una carga de UNI del selector de personajes desde offset de cart hasta buffer y consumidor.
5. Usar esos hallazgos para priorizar fallbacks y escoger funciones pequeñas para decompilación manual.
6. Repetir benchmark de juego, audio e input; actualizar este plan con métricas y completar las tareas demostradas.

## Documentos relacionados

- `recomp/README.md`: compilación y ejecución del recompilado.
- `docs/decomp/README.md` y `docs/archive/COMO_RETOMAR.md`: índice y handoff histórico de decompilación; el estado actual lo fija el maestro.
- `docs/plans/plan_dream_recomp.md`: integración del recompilador.
- `docs/plans/plan-uni-secciones-abiertas.md` y `docs/plans/plan-port-ps2-uni.md`: investigación y comparación de UNI.
- `docs/research/2026-09-29-time-release-counter.md`: mediciones del contador de tiempo/desbloqueos.
