# Reloj de ronda y judgement: lectura/escritura (08-nov-2026)

**Alcance:** determinar qué memoria leer o escribir para el reloj de ronda y el
indicador de *judgement* de KOF XI, y dejar herramientas reproducibles. No es
aceptación de gameplay ni cierra R01–R05.

> **Actualización 09-nov-2026:** el score del judgement quedó resuelto en
> **`0x8C27D392`** (`s16`, rango −90…+90; 0 = amarillo, positivo = P1,
> negativo = P2; reset por ronda; KO fija ±90; timeout decide por signo/0).
> Ver [`judgement-score-2026-11-09.md`](judgement-score-2026-11-09.md). Las
> secciones siguientes se conservan como histórico de la búsqueda.

## 1. Reloj de ronda — resuelto

Ya estaba documentado en
[`f4-round-clock-keyframes-2026-10-18.md`](f4-round-clock-keyframes-2026-10-18.md)
y se confirmó en este lote:

| Dirección | Uso |
|---|---|
| `0x8C27CB78` (u16) | reloj real de ronda, segundos; 99 al reset |
| `0x8C27CB7A` (u16) | subcontador de ~93 frames por segundo |
| `0x8C27CB7C` (u16) | recarga del subcontador |
| `0x8C27CB7E` (u16) | espejo/valor visible del reloj |
| `0x8C131E2C` (u16) | copia que usa el HUD |
| `0x8C35BF24` bit `0x00040000` | flag de **timeover** |

La actualización está en `fn_8c0a7964`; el cierre de ronda lo consume
`fn_8c0cb596`. Se puede **leer** como u16 y **escribir** con la herramienta de
diagnóstico nueva:

```sh
KOFXI_RAM_POKE=8C27CB78:0@6100+
```

En `f4-ai-match-timeout`, con el reloj forzado desde el frame 6100, el flag
`timeover` pasa a 1 en el frame 6170 y la escena de ronda cambia en el 6470
(corrida base). Es una intervención de host (PC 0), no una ruta natural.

## 2. Judgement — candidatos y límite

El FAQ describe el indicador: empieza amarillo (neutral), se desplaza a
rojo/azul según los golpes, y un KO lo mueve mucho. En este build **no se ha
confirmado una única dirección estable** para ese valor.

Pruebas hechas:

1. **Dumps completos de RAM** en frames 6175/6177 y 6201/6203 de
   `a029-resource-oswald-active-input-600`, alrededor de golpes naturales
   (P2 112→107→104 y después P1 112→107).
2. **A/B de candidatos** con `KOFXI_RAM_TRACE` sobre `0x8C27C900..0x8C27D000`,
   `0x8C199500..0x8C199E10` y `0x8C359900..0x8C359A00`.
3. **Watch de escrituras** con PC exacto para los candidatos.
4. **Poke** de candidatos y comparación del time-over.

Resultados:

| Candidato | Qué es según la evidencia | Estado |
|---|---|---|
| `0x8C27CBAA` / `0x8C27CDA2` | bytes de “último golpe” por lado: `0x55` neutral, `0x155` tras conectar; se resetean | No es un gauge persistente |
| `0x8C19952C` / `0x8C19952D` | contador de golpes: `+1` por golpe en el byte alto (PC `0x8C0AAB38`), reset en `0x8C0AAC68` | Global; no distingue lado |
| `0x8C3599DC` / `0x8C3599DD` | byte bajo = estado de animación/HUD (`0,16,32,33,34,48,64`), byte alto = contador de golpes | No es el gauge por lado |
| `0x8C35BDF8` / `0x8C35BDFC` | valores fijos 261/271 (posible fixed-point) escritos por un escritor de propiedades de objeto (`fn_8c0c1c04`) | Candidato sin confirmar |
| `0x8C199DEE` | cambia 0/256 en eventos; no se movió con el golpe de P2 | No identificado |

Poking `0x8C19952C` **retrasó** la transición de time-over de 6470 a 7202
frames, tanto a 0 como a `0x10000`, pero no cambió el resultado observable
(`side_bits/rank/gate` quedaron iguales). Eso indica que la dirección participa
en el flujo de resultado, pero no basta para identificarla como el valor del
indicador. Poking `0x8C19952C` desde el arranque además impide que versus llegue
a listo; por eso las pruebas usan `@frame+`.

**Conclusión:** el reloj está resuelto y se puede leer/escribir con precisión.
El judgement sigue **sin dirección confirmada**; el color parece derivarse de
contadores de golpe/estado, no de un único entero persistente. No se debe
declarar una dirección ni usarla como aceptación.

### Backlog para cuando haya ventana gráfica

Estos son los candidatos que hay que mirar contra el anillo del timer, no contra
una suposición. Para cada uno: leer antes/después de un golpe, escribir un valor
extremo con `KOFXI_RAM_POKE` y ver si el color/posición del anillo cambia.

| # | Dirección | Tamaño | Qué probar |
|---|---|---|---|
| J1 | `0x8C19952C` | 16/8 | Contador global de golpes; ya retrasó el time-over al escribir, pero no cambió el ganador observable |
| J2 | `0x8C3599DC` / `0x8C3599DD` | 16/8 | Byte bajo = estado HUD; byte alto = golpes. Ver si el anillo usa el byte alto |
| J3 | `0x8C27CBAA` / `0x8C27CDA2` | 16/8 | Marcas de último golpe por lado (`0x55`→`0x155`); ver si el anillo se colorea con la marca vigente |
| J4 | `0x8C35BDF8` / `0x8C35BDFC` | 16 | Valores 261/271 (posible fixed-point). Ver si se mueven con cada golpe y si el color los sigue |
| J5 | `0x8C199DEE` | 16 | Cambia 0/256; no se movió con el golpe de P2. Descartar o confirmar |
| J6 | `0x8C27CB84` / `0x8C27CB94` | 32 | Contadores monotónicos; probablemente tiempo/RNG, pero comprobar que el anillo no los lea |

Prueba mínima cuando haya ventana:

1. Captura del frame de un combate con el anillo amarillo.
2. Un golpe de P1; captura del frame siguiente y de la transición de color.
3. Repetir con P2.
4. Para cada candidato, leer su valor en esos frames y poking a valores
   extremos; una captura por valor.
5. Solo si el color cambia de forma reproducible, escribir/leer ese candidato
   como judgement.

No usar estos pokes para fixtures de R01 ni para aceptación; son diagnóstico de
producto/F4.

## 3. Herramientas añadidas

En `recomp/devices/register_devices.cpp`:

| Variable | Efecto |
|---|---|
| `KOFXI_RAM_TRACE=lo:hi:archivo` | un registro por frame: `u64 frame, u32 lo, u32 len, bytes` |
| `KOFXI_RAM_WATCH=addr[:1|2|4]` | escrituras con `frame`, `pc`, `addr`, ancho y valor |
| `KOFXI_RAM_POKE=addr:value[:8|16|32][@frame[+]]` | escritura de host; `@frame+` sostiene cada frame desde ese frame |

Todas son opt-in y no cambian el camino normal. `POKE` marca las escrituras con
PC 0.

## 4. Siguiente paso para cerrar judgement

1. Capturar el indicador en pantalla (renderer Vulkan/Lavapipe o el menú de
   debug) mientras se conoce el valor de los candidatos.
2. Correlacionar el **color/posición del anillo** con los candidatos y con los
   golpes; la referencia visual es la que falta.
3. Solo entonces probar una escritura que cambie el ganador de un time-over con
   un observable de resultado fiable (hoy `result` no distingue el ganador en
   las transiciones observadas).
4. No fabricar un valor de judgement para fixtures de R01 ni usar el poke como
   aceptación.

## Reproducción

```sh
# dumps de RAM completos en frames concretos (necesita KOFXI_TASK_TRACE para
# que corra el tick que también atiende el dump)
KOFXI_TASK_TRACE=/dev/null KOFXI_FRAME_DUMP_VALUE=6177 \
KOFXI_FRAME_DUMP_DIR=/tmp/dump-6177 \
KOFXI_RAM_TRACE=8C27C900:8C27D000:/tmp/ram.bin \
KOFXI_RAM_WATCH=8C19952C:2 KOFXI_RAM_POKE=8C27CB78:0@6100+ \
python3 scripts/run_recomp_versus.py --scenario recomp/scenarios/a029-resource-oswald-active-input-600.toml \
  --headless --binary build/recomp/games/kofxi/kofxi_boot --out /tmp/judge-run
```

Límites: las corridas son del recomp, no del original; los dumps incluyen stack
y objetos, y el `result` del muestreo no expone el ganador de todas las
transiciones. Este informe no cierra judgement ni R01–R05.
