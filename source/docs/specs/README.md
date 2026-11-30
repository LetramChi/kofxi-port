# Mapa y especificaciones del repositorio

> **Contratos formales disponibles en [OpenSpec](../../openspec/README.md).**
> El cambio de adopción contiene cinco capacidades y conserva los 32 IDs de
> estos documentos; está validado estructuralmente y pendiente de aceptación.
> Este directorio mantiene la explicación técnica y las fuentes. La
> [auditoría previa](../reports/openspec-y-archivo-2026-11-02.md) registra el
> estado anterior a la inicialización; el material histórico está en
> [el archivo](../archive/README.md).

**Corte documental: 2 de noviembre de 2026.** Base inspeccionada:
`b58aaa27e9c75c19c75577c9bd1470e52f2d6659`. Documenta lo existente;
no declara nuevas funcionalidades aprobadas ni pruebas ejecutadas.

> **Actualización 2026-11-05:** el [plan maestro](../plans/plan-maestro-decomp-port.md)
> y el [índice de evidencia](../reports/indice-evidencia-2026-11-05.md)
> reflejan el corte vigente. Este mapa conserva la auditoría del 2-nov.

## Por dónde empezar

| Quiero entender… | Documento |
|---|---|
| Los recursos, UNI, sprites y herramientas de modding | [Recursos y UNI](recursos-uni.md) |
| El visor, laboratorio, API, SQL y export estático | [Webapp](webapp.md) |
| Los botones y sus nombres canónicos | [Botones](botones.md) |
| La recuperación manual del ejecutable, BIOS y HAL propia | [Decompilación propia](decompilacion-propia.md) |
| La traducción estática, dispositivos AW y ejecución del C propio | [Integración DreamRecomp](dream-recomp.md) |
| Dónde vive cada familia de archivos y qué Markdown consultar | [Catálogo del repositorio](catalogo.md) |
| Qué se contrastó y qué documentación estaba desfasada | [Auditoría documental](../reports/orden-documental-2026-11-02.md) |
| Qué trabajo sigue y cuándo se considera terminado | [Plan maestro](../plans/plan-maestro-decomp-port.md) |

## Dos corrientes, tres superficies de trabajo

```text
ROM local → descifrado → filesystem → UNI / PAL / otros recursos
                                      │
                    parser + investigación + herramientas de edición
                                      │
                              ETL → SQLite → API / web / export

Ejecutable SH-4 ─┬→ Ghidra + análisis → C propio (decomp/) ─┐
                └→ DreamRecomp → C++ traducido ────────────┤
                                                         ▼
                                   runtime AW (recomp/), adaptadores,
                                   capturas y comparación por escenario
```

UNI describe datos; sus consumidores en el ejecutable explican su efecto.
La webapp permite inspeccionarlos, pero no equivale a ejecutar el juego.
La vía propia persigue código mantenible; DreamRecomp aporta ejecución,
servicios y un laboratorio para sustituir gradualmente funciones originales.
Son vías relacionadas, no dos ports completos e independientes.

## Estado resumido y dirección

| Línea | Existe | Falta para su objetivo |
|---|---|---|
| UNI/recursos | Parser, editores, censo estructural, mapas y experimentos runtime | Semántica y consumidores de todas las rutas/variantes; distinguir datos crudos, candidatos y comportamiento demostrado |
| Webapp | ETL, 12 tablas, API, visor, playground, investigación y export | Paridad documentada según interfaz; resolver discrepancias de versiones y límites de simulación; una visualización no acepta gameplay |
| C propio | BIOS, módulos C99, HAL y cuerpos semánticos/de registros | Cierre transitivo, integración y generalización; C escrito no implica port terminado |
| DreamRecomp | Traducción SH-4, dispositivos AW, ventana/audio, escenarios y overrides | Fidelidad independiente, cobertura, fullspeed sostenido y aceptación por plataforma |

El orden operativo sigue siendo **R01–R05 → F4/F5 → F6 → F7/F8 → F9**, según
el maestro. R01 permanece abierto: los estados naturales de
`0A23FE/0A24C8/0A24EE/0A24F8` ya están capturados y contrastados (4/4), y
`0C6338`/`0A377A` ya tienen contraste natural e IRQ; faltan el replay completo
con overrides C, los callees de `0C3B34`, el cierre transitivo y la aceptación
runtime. No cambia aquí la prioridad.

Los hitos son distintos: **H1**, port estático funcional sin fallback en su
corpus de aceptación; **H2**, además, lógica necesaria recuperada y mantenible
sin regenerarla del binario. Windows/Linux/macOS son destinos iniciales;
Switch/PS4 requieren viabilidad y pruebas reales. PS2 es segunda fuente y su
contenido exclusivo tiene alcance separado.

## Autoridad documental

1. El maestro decide alcance, estado operativo, prioridades y aceptación del port.
2. El manifiesto y su resumen generado aportan estados por dirección.
3. Estas especificaciones describen superficies, contratos y límites actuales;
   enlazan los detalles técnicos existentes sin crear otro backlog.
4. Código y evidencia fechada permiten contrastar las afirmaciones. Si discrepan,
   registrar la discrepancia; no dar por ejecutado lo que solo está implementado.
5. Informes, planes antiguos y handoffs conservan su fecha y dominio. Sus
   «siguientes pasos» no son órdenes actuales.

### Cómo leer los requisitos

Los IDs `REQ-UNI-*`, `REQ-WEB-*`, `REQ-DEC-*` y `REQ-REC-*` identifican
contratos documentados del sistema existente. Cada fila incluye escenario y
fuente de comprobación. **Inspeccionado** significa lectura de código o informe;
**histórico** significa resultado publicado, no repetido en este corte;
**pendiente** no equivale a fallo demostrado. La auditoría documental no concede
aceptación funcional nueva.

La consolidación inicial no tenía `openspec/`. Tras autorización del usuario se
inicializó OpenSpec 1.15.0 con esquema `spec-driven` y se migraron los contratos
al cambio [adopt-repository-specifications](../../openspec/changes/adopt-repository-specifications/proposal.md).
Su [diseño](../../openspec/changes/adopt-repository-specifications/design.md)
mantiene la correspondencia de IDs con las fuentes de este directorio.
Los deltas pasan validación estricta; la revisión humana, sincronización y
archivo siguen pendientes. No equivale a autorización de cambios de código.

## Mantenimiento

- Al cambiar un contrato, actualizar su especificación y enlazar prueba/informe.
- Al cerrar un lote o encontrar un bloqueo, actualizar el maestro; si cambia
  una función, mantener también su inventario conforme al procedimiento vigente.
- Mantener recetas en los README especializados y resultados en informes fechados.
- No copiar contadores históricos como porcentajes de juego completo.
- No mover o borrar experimentos para ordenar la navegación: el catálogo permite
  encontrarlos y conservar sus recetas. La limpieza física requiere otro alcance.
