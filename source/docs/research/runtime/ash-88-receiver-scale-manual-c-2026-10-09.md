# Escala de parámetros por receptor en C

Se recuperó `0x8C0A522C` como `uni_combat_receiver_scale`. La tabla de clases
usa `receiver_selector` con índice `(selector & 0x0c) >> 2` y stride `0x1f8`,
desde `0x8c27cbab`. Las clases `0..2` devuelven `1.0`; para las demás, si el
lector externo `(parameter_selector, record_index, field 1)` devuelve cero,
también devuelve `1.0`. En otro caso, calcula
`(75 - 5 * (parameter_class >> 1)) / 100.0`, conservando el truncamiento
entero previo y el retorno float en FR0 del SH-4.

El verificador restaura la RAM y los registros de una entrada real de Ash 88,
varía los cuatro selectores de clase, cuatro selectores de parámetro y cuatro
índices de registro. Los **64 casos únicos** comparan FR0 bit a bit y RAM
externa con el intérprete SH-4; todos pasan. La captura fuente está en
`artifacts/uni-decomp/ash-versus/f3-receiver-scale-candidate-2026-10-09b/uni-probe/receiver-scale-entry.{ram,json}`.

La implementación C se activó junto con el selector cercano/lejos, el
registrador de contacto y el helper de parámetro base en el mismo combate
contra Kim. El reporte registra 119 muestras sin diferencias de estado,
eventos visibles o RAM de los dos luchadores. Vida y stun conservan los mismos
valores. Se registran aparte una diferencia de ciclo de −2 en la primera
entrada y un PC de contexto distinto en `pending_action_write` en el frame
6025; los stores guest instrumentados que C omite tampoco se cuentan como
equivalencia de PC.

El informe reproducible es
[`ash-88-receiver-scale-manual-c-2026-10-09.json`](ash-88-receiver-scale-manual-c-2026-10-09.json).
Las clases y parámetros cubiertos pertenecen al snapshot capturado; la función
de cálculo superior `0x8C0A5378`, sus otros subhelpers y la matriz de
personajes/mecánicas siguen pendientes, así que esta fórmula no se presenta
como una regla universal de daño.
