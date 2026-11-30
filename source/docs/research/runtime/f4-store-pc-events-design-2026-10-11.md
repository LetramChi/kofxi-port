# Eventos por PC de store y cuerpos C: mecanismo, opciones y decision (11 octubre 2026)

Pendiente de evidencia del plan: «los eventos que la sonda emite por PC de store (`action_write`,
`pending_action_write`, `action_selection_context`, `action_commit_args`,
`external_parameter_result`) quedan como observaciones no verificadas en las filas de contacto:
cuando un cuerpo C ejecuta esos stores no hay PC que observar».

## 1. Por que no salen, medido en el codigo

El sondeo los emite comparando el **PC de la instruccion que escribe**:
`recomp/devices/uni_probe.cpp:564` (`0x8C0B476C`/`0x8C0B4D10`, los pares de contacto), `:602`
(`0x8C07FF98`) y `:656` (`0x8C06E538`, el commit de accion). Ese PC lo pone el codigo generado al
ejecutar el store traducido, o un cuerpo C cuando llama a `write16_at(pc, ...)`/`write32_at(pc, ...)`.

Los cuerpos C recuperados **no** lo hacen asi. Escriben por los ayudantes de `decomp/hal/hal_mem.h`
(`hal_mem_write8`/`hal_mem_write16`/`hal_mem_write32`, funciones `static inline`), que escriben
directo sobre `g_hal_mem_ram` y **no pasan por el gancho de memoria**: ni llevan PC ni son visibles
para la sonda. Ejemplo real en `decomp/kofxi/src/uni.c` (`uni_record_contact_pair`, `0x8C0B4C86`):
`hal_mem_write8(defense_queue_record, 1u)` y once escrituras mas del mismo estilo, incluida la cola
de pares que la sonda vigila por `0x8C0B476C`.

De ahi que la fila de contacto sea correcta (la RAM y el estado se comparan igual) pero los eventos
observados falten: la sonda describe stores del codigo generado, y en esa ruta los stores los hace C.

## 2. Opciones

- **A. Que los cuerpos C pasen el PC del store original.** Anadir a `hal_mem.h` variantes con PC
  (`hal_mem_write8_at(pc, addr, value)`, etc.) que la plataforma engancha al mismo camino que
  `DcMemory::write*_at`, y que el transcodificador emita esas variantes en lugar de las actuales.
  Ventaja: no hay ABI nueva ni puente, y **los eventos existentes salen sin tocar la sonda**, porque
  el PC vuelve a estar presente. Coste: tocar el transcodificador y regenerar los cuerpos.
- **B. ABI nueva para que el cuerpo C *describa* el evento.** Ampliar `UniSec4Calls` con una entrada
  de tipo «store observado» y que el puente la reenvie al emisor de eventos. Ventaja: el cuerpo C
  puede describir un store que no ejecuta tal cual (porque calcula el resultado internamente).
  Coste: ABI, puente, y mantener a mano la correspondencia con la sonda.

## 3. Decision

**Se elige A**, porque es la que deja una unica fuente de verdad (el PC del store) y no obliga a
duplicar en C la logica de los eventos. B queda como reserva para el caso en que el cuerpo C no
ejecute el store sino que decida su resultado, que hoy no esta documentado en ningun cuerpo
transcrito.

**Y se difiere su implementacion**, con el motivo explicito: es un refinamiento de *evidencia* -las
filas de contacto ya se aceptan comparando RAM y estado, y el estado observable cuadra-, no un
criterio de aceptacion de F4, F5 ni F6. Su valor es que la sonda describa tambien la ruta C, y eso
pasa por delante solo cuando no haya trabajo de plan pendiente con criterio de aceptacion detras.
Queda escrito aqui para que la decision y su razon no se pierdan, y para que quien lo retome no
tenga que rehacer el diagnostico: el gancho es `write_instruction_pc`, el hueco son los ayudantes
`hal_mem_write*` de `decomp/hal/hal_mem.h`, y el caso de referencia es `uni_record_contact_pair`.
