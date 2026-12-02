# REA: utilidad y límites para esta investigación

Actualización 23-oct: REA ya detecta Ghidra 12.1.4 y JDK 21 disponibles. Su
interfaz raw/puente Windows conserva restricciones de admisión; para SH-4 se
usó directamente el headless instalado en un proyecto aislado. Se midieron los
siete handlers UNI. Ver [diagnóstico actual](rea-ghidra-availability-2026-10-23.json)
y [análisis realizado](uni-extra-ghidra-bodies-2026-10-23.md). El diagnóstico
siguiente conserva el estado histórico anterior.

Se leyó el skill `reverse-engineer-anything` versión 42 y se consultó el MCP
REA 6.7.0 mediante `binary_session`. Diagnóstico resumido en
[rea-windows-capabilities-2026-10-22.json](rea-windows-capabilities-2026-10-22.json).
Es un diagnóstico del servidor, no Evidence de análisis de la ROM. No se abrió
ningún binario ni se cambió la configuración de REA.

## Aplicación a los pendientes

| Pregunta | Aporte posible de REA | Situación en este Windows |
|---|---|---|
| Gato: entrada a 213 y rama de llamada de A03F | Xrefs, callers y flujo de valores del binario original, contrastados con la acción UNI | Sin proveedor nativo configurado; el perfil Ghidra Windows anunciado no admite raw SH-4 |
| Duck King: entrada a 207 y salida del wait antes de A061 | Seguir condición del wait y escrituras que la satisfacen | Mismo límite; continuar con desensamblado y trazas del proyecto |
| A029 y forwarder 0x8C096792 | Grafo de callees y fronteras no resueltas | Útil cuando exista un proveedor que admita el target y la arquitectura |
| Recomp Windows / problemas del host | Inspección del PE x64 compilado | El formato entra en el perfil anunciado de Ghidra; faltan Ghidra y Java configurados en REA |
| Equivalencia con original (EQ-01) | Organizar comparaciones y correlación con mappings explícitos | No produce por sí solo la corrida original con los mismos inputs |

Ghidra se reporta `not_configured` (`GHIDRA_INSTALL_DIR` ausente y Java sin
ruta absoluta válida para el lanzador Windows). Hopper se reporta
`unsupported_host`; IDA y Kuna, `not_configured`. El perfil Windows Ghidra P0
declara PE x86/x64/ARMNT/ARM64 y raw 6502 explícito; no inferir soporte SH-4
desde el soporte general de Ghidra. `capture_process_scenario` también declara
`unsupported_host`: requiere Linux o macOS. Instalar solo Ghidra no elimina
estos límites del perfil REA.

## Revisión del proceso actual

El método del skill exige separar observación, inferencia y desconocidos.
La corrida Gato actual cumple esa separación: observa 210→211→212 y daño,
pero no declara que 213 sea la etapa siguiente ni cierra A03F. El acercamiento
y los pulsos cambian simultáneamente respecto de los antecedentes: atribuir
el resultado exclusivamente al contacto requiere un control con los mismos
pulsos y sin acercamiento.

Para cerrar cada hoja sigue haciendo falta:

1. Ruta que ejecute la rama objetivo (A03F con el bit previo encendido;
   A061 después del wait).
2. Mismo escenario, seed, flash y binario; variar únicamente la selección del
   override, registrando también cambios locales del código y entorno efectivo.
3. Contador o traza que confirme que se ejecutó la hoja en el caso C.
4. Capturas comparables de RAM completa y revisión de ciclos; una ausencia de
   diferencias con cero ejecuciones no valida la hoja.
5. Para equivalencia con el original, referencia independiente con los mismos
   inputs. Comparar C contra el guest del recomp cubre otra afirmación.

`verify_reconstruction` evalúa afirmaciones finitas declaradas; un PASS solo
cubre esas afirmaciones y su evidencia. No convierte los NDJSON existentes en
una certificación automática de equivalencia. No se ejecutó ese verificador
ni se generaron Evidence IDs de análisis nativo en esta revisión.

## Decisión

Adoptar las reglas de evidencia y usar REA de forma selectiva cuando el
proveedor admita el target. Continuar ahora A03F/A061 con las herramientas SH-4,
UNI y el arnés existentes. Mantener separado el análisis del PE host del de la
ROM guest: un xref del ejecutable recompilado no es un xref del programa SH-4.
