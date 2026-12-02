# Captura manual útil de Duck y Gato en Windows

Actualización: [replay completo sin divergencias](manual-replay-cpu-baseline-2026-10-22.md)
y [Duck Dance 203 aislado en headless](duck-dance-natural-203-2026-10-22.md).
Los pasos de reproducción planteados al final ya se ejecutaron en ese alcance.

Sesión del usuario: `artifacts/freeplay-windows/20261022T225839.946421Z`.
Terminó al cerrar la ventana, exit 0. `events.ndjson` contiene 3651 eventos
`frame`, consecutivos de 0 a 3650; `inputs.csv` y keyframes de escena están
presentes. Build SHA-256:
`40240118508ecb81465d29050e0a79170f925530c06b5637ec2475d2b1ec4381`.
Configuración `KOFXI_C_FUNCS=none`; entrada manual, sin selección automatizada.
No fue una corrida del original en Flycast.

## Gato: cadena natural confirmada

P1 es Gato (`char_id=13`). La captura observa:

| Frame global | Acción P1 | Salud del miembro activo P2 en teams[] |
|---:|---:|---:|
| 3145 | 210 | 37 |
| 3167 | 211 | 28 |
| 3199 | 212 | 20 |
| 3291 | 0 | consultar miembro siguiente tras KO |

La cadena 210→211→212 repite con entrada humana el resultado del escenario
headless. 210 dura 22 muestras, 211 dura 32 y 212 dura 92; 213 no aparece en
las muestras de `fighters[]` de Gato. Hay muchos pulsos durante el movimiento,
por lo que el log no identifica por sí solo qué tres comandos consumió el
selector. Queda grabada la secuencia completa para reproducción posterior.

`fighters[1]` reporta objeto nulo en este tramo; para la salud del rival se
leyó `teams[1].chars[teams[1].point]`. No atribuir acción 65535/char 255 de
ese resumen a una ausencia real de oponente: `actors[]` conserva la enumeración.

## Duck: la danza observada entra en 203

Después del tag, Duck (`char_id=8`) queda activo desde frame 3351. Se registran
dos intentos relevantes:

| Frame | Máscara P1 / acción observada |
|---:|---|
| 3422 | 547 = down + HP + HK + E |
| 3424 | 515 = HP + HK + E; acción 160, no 203 |
| 3506..3508 | 32 = down |
| 3509 | 0 = liberado |
| 3510..3513 | 32 = down |
| 3514..3520 | 515 = HP + HK + E, dirección liberada |
| 3516..3589 | acción 203 (74 muestras) |
| 3590 | acción 305, salud Duck baja de 112 a 100 |

El usuario identificó visualmente Duck Dance y consumo de super; la secuencia
down/down/CDE observada y la entrada a 203 vinculan esa observación con la
acción 203. Los eventos no exponen el medidor: el consumo queda como
observación del usuario, no como medición numérica de esta captura.
La salida de 203 coincide con daño recibido; no se describe como finalización
normal de toda la animación. La secuencia exitosa es evidencia de suficiencia
en ese contexto, no prueba que liberar down sea un requisito universal.

No aparecen 206/207 en `fighters[]` de Duck en esta sesión. La hipótesis
anterior «207 = Duck Dance» queda retirada; su diferencial A061 vía 206→207
sigue válido como experimento sintético, pero falta identificar naturalmente
el movimiento al que corresponde esa ruta.

## Siguiente trabajo sin más pruebas manuales

Conservar CSV y flash inicial y reproducir la sesión en headless; aislar el
prefijo que selecciona 203 y traducirlo a un escenario corto si hace falta.
No pedir repetir estos movimientos: la grabación ya contiene los inputs.
Para A03F, la cadena natural no aporta entrada a 213, pero el diferencial
sintético de la rama helper ya pasó. Para A061, buscar la entrada natural a
206 por otra ruta; insistir en Duck Dance para alcanzar 207 no está justificado.
