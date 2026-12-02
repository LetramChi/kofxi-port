# Extra E: requisitos antes de recuperar el C completo

Inspección estática del recompilado y de la ROM original. Todavía no es un
contrato verificado ni una implementación C de E/helper.

## Flujo original

- E entra en `8c084c86`, guarda PR y reserva 16 bytes (20 propios).
- Consume un s16 de stream, lo guarda/recarga como word y lo pasa por r4.
- Lee de `8c084cec` el destino de JSR: inicialmente **`8c095110`**.
- El helper reserva otros 12 bytes: máximo anidado de 32 bytes.
- El helper devuelve por FR0. E lo guarda en stack **antes** de decidir modo;
  solo los modos bajos 1/2 escriben el resultado en destino y limpian dos
  campos del canal. Retorna dos bytes aun en modos inactivos.
- Hay un poll en la entrada de E y otro en la del helper.

Con precisión simple, SZ=0 y literales originales, el helper convierte el
operando u8.8: `low_byte / 256.0f + high_byte`. La constante está en
`8c09514c`. El signo temporal de la lectura word no da un resultado negativo:
el helper vuelve a extraer ambos bytes sin signo.

## Accesos que el puente debe distinguir

1. Accesos etiquetados `_at`, incluidos spills y escrituras de E.
2. Lecturas `read8_fast/read16_fast/read32_fast` del helper. Con la ruta RAM
   rápida habilitada pueden leer directamente el backing sin pasar por los
   observadores virtuales. Con esa ruta deshabilitada o fuera de RAM, usan el
   acceso normal. Sustituirlas por lecturas etiquetadas añade observaciones
   y cambia el contrato.
3. Parejas FMOV: `read_pair/write_pair` usan dos accesos ordinarios de 32 bits,
   no uno de 64 ni accesos `_at`. La pareja debe capturarse antes de que un
   observador pueda modificar los registros que la originaron.

El puente FPU de D ya conserva los stores ordinarios y los bits FR/XF, FPUL
y FPSCR. E requiere además callback de lectura rápida y llamadas con el
contexto FPU completo, no solo `UniSec4Regs`.

## Matriz pendiente

- Todos los operandos u16 en el dominio de precisión simple; operandos y
  destino solapados con stack; destino original y literal alterado mediante
  un callee de prueba explícito.
- PR/SZ/FR/RM, NaNs/infinitos/ceros, efectos exactos de FPUL y ambas bancadas.
  El comportamiento de PR=1 del recompilado actual no establece legalidad ni
  excepciones del hardware; no se debe generalizar el cálculo u8.8 a ese modo.
- Ruta rápida RAM habilitada/deshabilitada, aliases P1/P2 y P4, y RAM/MMIO
  mixto. Comparar presencia/ausencia de observaciones y su PC, además de bytes.
- IRQ/RTE a ambas entradas y plazos entre ellas, clocks de 64 bits y retornos
  no locales desde cada nivel, conservando el hook de la llamada indirecta.
- Casos contra instrucciones y contra cuerpo emitido cuando sus calendarios
  de polls difieran. Comparación independiente con Flycast/hardware pendiente.

El corpus Duck/Gato actual no observa E. Un replay con contador cero no puede
aceptarlo. Antes de pedir otra partida, buscar sus registros en el corpus UNI
y preparar una ejecución automatizada o casos capturados reproducibles.
