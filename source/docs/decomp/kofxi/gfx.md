# gfx — driver de gráficos (PVR2/Holly, callbacks de IRQ)

> Tablero: `../README.md` · Tracker: `progress.md` · Convenciones: `../../../decomp/CONVENTIONS.md`
> Contexto previo: `registry.md` (§ `irq_dispatch_trampoline`, § `gfx_irq_handler`) — ahí está
> mapeada la cadena completa hasta el tercer nivel de despacho. Esta nota cubre el **cuarto
> nivel**: los 6 callbacks reales que corren cuando llega cada una de las 14 fuentes de IRQ
> gráficas.

Estado: **5 levantadas** en `decomp/kofxi/src/gfx.c` (`gfx_frame_phase_dispatch`,
`gfx_hblank_in_handler`, `gfx_hazard_strip_handler`, y desde 2026-09-21 `gfx_irq_handler` y
`gfx_ta_overflow_handler`, ver § Levantamiento al final), más `gfx_list_transfer_complete`,
`gfx_pvr_read_reg` y `gfx_ta_capture_pointers` (§ Levantamiento de `gfx_list_transfer_complete`),
y `gfx_vblank_in_handler` y `gfx_end_of_render_handler` (§ Levantamiento de los handlers de
vblank y fin de render). **Los 6 callbacks de IRQ gráficos están levantados.** Más 2 funciones sin renombrar
(`FUN_8c028260` watchdog, `FUN_8c0298a0` scheduler de tareas) documentadas por comentario.
Struct nuevo (`GfxTaState`), 15 globals nuevos.

Confianza: **A** alta (bytes, asm, xrefs), **M** media, **B** baja.

## La cadena completa (recordatorio de `registry.md`)

```
irq_dispatch_trampoline (0x8C039342)     tabla de VBR, decide el nivel
  └─> registry_dispatch_category (0x8C03931C)
        └─> gfx_irq_handler (0x8C042AA0)   ack de hardware + callback por fuente
              └─> LOS 6 CALLBACKS DE ESTA NOTA
```

`gfx_irq_handler` llama `entry.pfn(&g_gfx_irq_last_source, entry.arg)`, con
`entry = 0x8C148EF4 + 0x30 + source_id*16` (tabla en BSS, leída en runtime en la sesión
anterior). Los 6 callbacks de esta nota **ignoran ambos parámetros** — ninguno lee ni
`p_source_id` ni `p_arg`; cada uno sabe implícitamente qué fuente es porque es una dirección
de función distinta por fuente (salvo el genérico, que sí lee `*p_source_id` para diferenciar
entre sus 9 fuentes).

## Tabla de las 14 fuentes → 6 callbacks (punto de partida, de `registry.md`)

| source_id | fuente de IRQ | callback | esta nota |
|---|---|---|---|
| 0x11 | PVR-DMA | `0x8C052CE0` | `gfx_list_transfer_complete` |
| 0x12 | ch2-DMA | `0x8C052CE0` | `gfx_list_transfer_complete` |
| 0x13 | YUV DMA | `0x8C052CE0` | `gfx_list_transfer_complete` |
| 0x14 | **End of Render** | `0x8C028396` | `gfx_end_of_render_handler` |
| 0x15 | Punch Through List | `0x8C052CE0` | `gfx_list_transfer_complete` |
| 0x16 | Translucent Mod Vol | `0x8C052CE0` | `gfx_list_transfer_complete` |
| 0x17 | Translucent List | `0x8C052CE0` | `gfx_list_transfer_complete` |
| 0x18 | Opaque Mod Vol | `0x8C052CE0` | `gfx_list_transfer_complete` |
| 0x19 | Opaque List | `0x8C052CE0` | `gfx_list_transfer_complete` |
| 0x1A | ERR Hazard Strip Buffer | `0x8C026FEE` | `gfx_hazard_strip_handler` |
| 0x1B | ERR TA Object List Ovf | `0x8C052F88` | `gfx_ta_overflow_handler` |
| 0x1C | ERR TA Param Ovf | `0x8C052F88` | `gfx_ta_overflow_handler` |
| 0x1D | **V Blank-in** | `0x8C0282C6` | `gfx_vblank_in_handler` |
| 0x1E | H Blank-in | `0x8C026FE0` | `gfx_hblank_in_handler` |

## El patrón común: `gfx_frame_phase_dispatch` (0x8C043CA0) — **lifted**

**Esto es lo más importante de la sesión.** Los 4 handlers de "eventos de frame" (vblank,
end-of-render, hblank, hazard-strip) terminan llamando, todos, a la misma función con un
**id de fase de frame** pequeño:

| handler | fase que reporta a `gfx_frame_phase_dispatch` |
|---|---:|
| `gfx_end_of_render_handler` | 0 |
| `gfx_vblank_in_handler` | 1 |
| `gfx_hblank_in_handler` | 2 |
| `gfx_hazard_strip_handler` | 4 |

```c
int gfx_frame_phase_dispatch(int phase_id) {
    entry = tabla_de_fases[phase_id];   // tabla de {pfn, arg} en 0x8C148E74
    entry.pfn(entry.arg);               // SIN chequeo de NULL ni de rango
    return 0;
}
```

**El callback recibe UN solo argumento.** Sólo se carga r4 y el delay slot del
`jsr` lo pisa con `entrada.arg`; r5 y r6 quedan con lo que hubiera. El
decompilado de Ghidra muestra tres argumentos, pero eso es una suposición
suya, no lo que hace el código. Por eso en el port el despacho va por la
familia `void(uint32_t)` de la tabla de despacho.

**La base de la tabla es una constante del pool, no una global.**
`mov.l 0x8C043CE0,r3` carga el long que hay en 0x8C043CE0, que vale
0x8C148E74: quien cambie la tabla cambia su *contenido*, nunca su dirección.
En el C es un `#define`, no una lectura por `hal_mem`.

Es un **cuarto nivel de indirección**, más fino que `gfx_irq_handler`: mientras ese
despacha por *fuente de hardware*, este despacha por *fase lógica del frame*. Vblank-in y
End-of-Render además llaman a una segunda función común, `FUN_8c0298a0` (sin renombrar,
ver más abajo — un recorrido de lista enlazada tipo scheduler de tareas), con el mismo
`phase_id`. **Dos "buses de eventos de frame" en paralelo**, uno list-based
(`FUN_8c0298a0`) y uno table-based (`gfx_frame_phase_dispatch`).

### La tabla de fases: resuelta en runtime

> **Corrección.** Una versión previa de esta nota describía aquí una
> "anomalía sin resolver": que la tabla tenía 4 slots, que solo el 0 tenía
> puntero válido y que la función no validaba NULL pese a usarse con `id=4`.
> **Era un error de lectura.** `0x8C043CE0` no es la tabla: es el **pool que
> guarda el puntero a la tabla**. El `mov.l 0x8c043ce0,r3` carga el long que
> hay ahí, y ese long vale `0x8C148E74`. Lo que la versión previa leyó como
> "slot 0 = 0x8C148E74" era el puntero mismo, y los ceros siguientes eran el
> resto del pool.

La tabla real está en **`0x8C148E74`**, que está en BSS — fuera de la imagen
cargada (`0x8C010000–0x8C13281F`). Por eso en la imagen estática solo se ven
ceros: **se rellena en el arranque**, igual que la tabla de callbacks de
`gfx_irq_handler` y que las listas del registro. No hay anomalía; hay el
mismo patrón de siempre en este binario.

Leída con flycast en un boot real:

| fase | quién la usa | pfn | arg |
|---:|---|---|---|
| 0 | `gfx_end_of_render_handler` | `0x8C010C74` | 0 |
| 1 | `gfx_vblank_in_handler` | `0x8C0429E0` | 0 |
| 2 | `gfx_hblank_in_handler` | `0x8C010CA0` | 0 |
| 3 | sin uso conocido | `0x8C0429E0` | 0 |
| 4 | `gfx_hazard_strip_handler` | `0x8C0429E0` | 0 |
| 5 | sin uso conocido | `0x8C010C8A` | 0 |

**Seis slots poblados como mínimo, ninguno NULL.** El `id=4` del handler de
hazard cae dentro y apunta a una función válida, así que tampoco hay acceso
fuera de rango. `0x8C0429E0` aparece tres veces: es el destino por defecto
compartido.

### Y de paso cierra una pregunta vieja del repo

`0x8C010C74` y `0x8C010C8A` son **exactamente** las dos funciones que
`../kofxi/README.md` cita como "ejemplos verificados" de funciones que Ghidra
no identifica porque solo se alcanzan por tabla de punteros. Se usaban como
prueba de que el inventario es un subconteo, pero sin saber qué hacían.

Ahora se sabe: son los **callbacks de fase de frame** de las fases 0 (fin de
render) y 5. La tabla que las alcanza es ésta.

## `gfx_vblank_in_handler` (0x8C0282C6) — V Blank-in — confianza A en flujo, M en campos

```c
int gfx_vblank_in_handler(int *p_source_id, void *p_arg); // ambos parámetros ignorados
```

Es el latido de frame, confirmado. Algoritmo (ya adelantado por el orquestador, completado
aquí):

1. Si `g_dwVblankPending` (`0x8C14BD98`) == 0, salta directo al paso 4.
2. Si no, decrementa `g_nVblankDeferCounter` (`0x8C14BDA4`, con signo). Si el resultado
   sigue siendo `>= 0` (`cmp/pz`), también salta al paso 4. **Solo actúa cuando el
   contador se vuelve negativo** — es un "cada N vblanks", no cada vblank.
3. Cuando el contador se vuelve negativo:
   - `entry = *g_pVblankCurrentEntry` (`0x8C14BDA0`); `entry->+0x14 = 8` (un "tipo de
     evento", constante).
   - Compara `entry->+0x24` (unsigned) contra `g_dwVblankListThreshold` (`0x8C14ABB4`).
   - Si `entry->+0x24 < threshold`: según `g_dwVblankMaskSetFlag` (`0x8C14ABD8`), hace
     `g_dwVblankPendingMaskSet |= (1 << entry->+0x24)` **o**
     `g_dwVblankPendingMaskClear &= ~(1 << entry->+0x24)` — **dos máscaras globales
     distintas**, confirmado leyendo los dos literales de pool por separado (no es un
     set/clear sobre la misma máscara, como parecía a primera vista en el ASM).
   - `entry->+0x24 = -1` (reset); `g_dwVblankPending = 0`.
4. Tramo final, **siempre se ejecuta** (incluso si los pasos 2-3 se saltaron):
   llama al watchdog `FUN_8c028260` (`bsr`), luego `FUN_8c0298a0(phase=1)` y
   `gfx_frame_phase_dispatch(phase=1)`; incrementa `g_dwVblankCounter` (`0x8C14AB78`).
   Retorna 0 siempre.

## `gfx_end_of_render_handler` (0x8C028396) — End of Render — confianza A en flujo, M en campos

```c
int gfx_end_of_render_handler(int *p_source_id, void *p_arg); // ignorados
```

Estructura paralela a vblank, pero con su **propio juego de globals** (no comparte estado
con vblank salvo indirectamente vía el watchdog, ver abajo):

1. Si `g_dwEorPending` (`0x8C14BD8C`) == 0, retorna 0 de inmediato — no hay tramo
   "siempre se ejecuta" aquí (a diferencia de vblank).
2. Ring buffer de 8 entradas en `g_pGfxFrameScheduleTable` (`0x8C14A238`) + offset
   `0x938` (índice, wrap con `&7`) y `+0x914` (array de 4 bytes por slot): guarda un
   delta de timer leído del TMU en `0xFFD8000C` por slot — mide el tiempo entre renders
   consecutivos. De paso pone `g_dwEorPending = 0`.
3. `entry = *g_pEorCurrentEntry` (`0x8C14BD90`); `entry->+0x14 = 6` (nótese: **6, no 8**
   como en vblank — confirma que son "tipos de evento" numerados distintos, uno por
   fuente). Si `entry->+0x8` (probable puntero a función) != 0, llama a `FUN_8c045860`
   con argumento `entry->+0x3c` — un callback opcional por entrada.
4. Igual patrón que vblank pero con offsets propios: compara `entry->+0x20` (nótese:
   **0x20, no 0x24**) contra `g_dwEorListThreshold` (`0x8C14ABB0`); set/clear de bit en
   `g_dwEorPendingMaskSet` (`0x8C14ABC8`) / `g_dwEorPendingMaskClear` (`0x8C14ABBC`)
   según `g_dwEorMaskSetFlag` (`0x8C14ABD4`). `entry->+0x20 = -1`.
   **Corrección (levantamiento):** el callback se llama cuando `entry->+0x8` es
   **cero**, no distinto de cero; y todo el paso 4 se salta si el global
   `0x8C14BDC0` no es cero. Ver § Levantamiento de los handlers.
5. Guarda `entry` en `g_pEorLastEntry` (`0x8C14BD94`) — cache del último procesado, sin
   equivalente documentado en vblank. Llama `FUN_8c0298a0(phase=0)` y
   `gfx_frame_phase_dispatch(phase=0)`.

**Los offsets de "tipo de evento" y "umbral" difieren entre vblank (+0x14=8, +0x24) y EOR
(+0x14=6, +0x20)** — son structs distintos o el mismo struct con variantes por tipo de
evento; no se determinó cuál. Ambos comparten la forma general (tipo, umbral, dos
máscaras, reset a -1), lo que sugiere una **estructura genérica de "evento de lista"**
reutilizada con distintos offsets según la fuente — candidato fuerte a un
`struct GfxListEvent` común, pero no se confirmó lo suficiente para tipar en Ghidra.

## `gfx_list_transfer_complete` (0x8C052CE0) — el genérico, 9 fuentes — confianza A en rol, M en detalle

Ghidra no tenía límites de función; se creó (500 bytes, ~250 instrucciones — la función
más grande de las 6 con diferencia).

```c
int gfx_list_transfer_complete(int *p_source_id, void *p_arg); // p_arg ignorado
```

**Cómo distingue las 9 fuentes** (la pregunta explícita del orquestador): lee `*p_source_id`
(el valor que `gfx_irq_handler` acaba de guardar en `g_gfx_irq_last_source`) y lo usa dos
veces:

1. **Para elegir el descriptor activo**: si `source_id == 0x11` (PVR-DMA), usa
   `g_abGfxTaState.pPvrDmaDescriptor` (struct `GfxTaState`, `+0x18`); para las otras 8
   fuentes, usa `g_abGfxTaState.pTaDescriptor` (`+0x1c`). **Dos descriptores/colas
   distintos**: uno para el motor PVR-DMA, otro compartido por ch2-DMA, YUV y las 6
   listas de despliegue. Si el descriptor elegido es `NULL`, retorna 1 sin hacer nada
   (motor no inicializado o inactivo).
2. **Para marcar qué lista terminó**: switch sobre `source_id` que hace
   `OR` de un bit en `descriptor->+0x1e` (uint16): `0x19→1, 0x18→2, 0x17→4, 0x16→8,
   0x15→0x10`, y valores de pool para `0x11/0x12/0x13`. Es un **acumulador de bits de
   "lista terminada"**, un bit por fuente.

Después de marcar el bit, compara `descriptor->+0x1e` (acumulado) contra
`descriptor->+0x1c` (máscara esperada): si el acumulado no cubre completo lo esperado,
**retorna sin hacer más nada** — es una **barrera de sincronización**: espera a que todas
las listas/fuentes habilitadas hayan avisado antes de seguir.

Cuando la barrera se cumple y hay trabajo encolado (`descriptor->+0x8==4` y
`descriptor->+0x30 > 0`, un contador de transferencias pendientes), **arranca la
siguiente transferencia encolada**, eligiendo entre **dos motores de DMA** según el bit 3
de `descriptor->+0x4`:

- **DMAC del propio SH-4, canal 2** (`CHCR2` en `0xFFA0002C`, coordinado con
  `SB_C2DSTAT`/`SB_C2DLEN` de Holly en `0xA05F6800`/`0xA05F6804` — confirmado contra
  `flycast/core/hw/holly/sb.h`).
- **Motor PVR-DMA directo de Holly**: `SB_PDAPRO` (`0xA05F7C80`, rango de direcciones),
  luego `SB_PDSTAP`/`SB_PDSTAR`/`SB_PDLEN`/`SB_PDDIR` (`0xA05F7C00/04/08/0C`) cargados
  desde `descriptor->+0x14/+0x10/+0xc/+0x3c` (destino/fuente/longitud/dirección), y
  finalmente `SB_PDTSEL = source_id`, `SB_PDEN = 1`, `SB_PDST = 1`
  (`0xA05F7C10/14/18`) — arranca la transferencia. Todas las direcciones confirmadas
  por grep contra `sb.h`.

Cuando no queda trabajo encolado (o no aplicaba), cae al tramo final: actualiza un ring
buffer de 32 entradas (máscara `0x1f`) en tres sub-arrays de `g_abGfxTaState`
(`+0x2e`/`+0x34`/`+0x3a`, elegido por `descriptor->+0x20 ∈ {0,1,2}`), mide un delta de
tiempo con el mismo TMU (`0xFFD8000C`) vía `FUN_8c0fc2cc`, llama al callback opcional
`descriptor->+0x18` si está presente, y llama a `FUN_8c026500` (sin analizar) para
propagar el evento más allá. Retorna 1 en el camino normal.

**No se creó un struct formal para el descriptor** (offsets `+0x4,+0x8,+0xc,+0x10,+0x14,
+0x18,+0x1c,+0x1e,+0x20,+0x24,+0x28,+0x2c,+0x30,+0x34,+0x38,+0x3c` identificados por uso,
pero la confianza en varios de ellos es M/B) — queda para una sesión dedicada si se
levanta esta función a C.

## `gfx_ta_overflow_handler` (0x8C052F88) — los 2 overflows del TA — confianza A

Ghidra no tenía límites; se creó (58 bytes). La función más simple de las 6 no triviales:

```c
int gfx_ta_overflow_handler(int *p_source_id, void *p_arg); // p_arg ignorado
```

Lee `*p_source_id` y `arg_común = g_abGfxTaState.pTaDescriptor` (`+0x1c`, el **mismo**
descriptor que usa `gfx_list_transfer_complete` para las 8 fuentes no-PVR-DMA):

- `source_id == 0x1B` (Object List Pointer Overflow): si
  `g_abGfxTaState.pfnObjListOverflow` (`+0x10`) no es NULL, lo llama con `arg_común`.
- `source_id == 0x1C` (ISP/TSP Param Overflow): si
  `g_abGfxTaState.pfnParamOverflow` (`+0x14`) no es NULL, lo llama con `arg_común`.

Retorna 1 siempre. Confirma que `g_abGfxTaState` es efectivamente el estado central del
TA: agrupa tanto los descriptores de cola (consumidos por el handler genérico) como los
callbacks de error de ese mismo TA.

## `gfx_hblank_in_handler` (0x8C026FE0) y `gfx_hazard_strip_handler` (0x8C026FEE) — triviales, confianza A — **lifted**

Ghidra no tenía límites; ambas de 14 bytes. Idénticas en forma, cada una llama
directamente a `gfx_frame_phase_dispatch` con su propio id:

```c
int gfx_hblank_in_handler(int *p_source_id, void *p_arg) {
    gfx_frame_phase_dispatch(2);
    return 1;
}
int gfx_hazard_strip_handler(int *p_source_id, void *p_arg) {
    gfx_frame_phase_dispatch(4);
    return 1;
}
```

> **Corrección.** Una versión previa de esta nota escribía
> `return gfx_frame_phase_dispatch(2);`, que devolvería **0**. El ASM devuelve
> **1**: el valor sale del `mov #1,r0` en el delay slot del `rts`, o sea
> después de la llamada, y pisa r0.
>
> ```
> 8C026FE0  sts.l pr,@-r15
> 8C026FE2  mov.l 0x8c027040,r3   ; = 0x8C043CA0 (gfx_frame_phase_dispatch)
> 8C026FE4  jsr   @r3
> 8C026FE6  _mov  #2,r4           ; delay slot: la fase
> 8C026FE8  lds.l @r15+,pr
> 8C026FEA  rts
> 8C026FEC  _mov  #1,r0           ; <- devuelve 1
> ```

`gfx_hazard_strip_handler` usa `id=4`, que está dentro de la tabla y apunta a
`0x8C0429E0` (ver § La tabla de fases). No hay acceso fuera de rango.

El destino del `jsr` es una constante del pool (0x8C027040 contiene
0x8C043CA0), no un puntero variable, así que en el C es una llamada directa y
no pasa por la tabla de despacho.

Levantadas en `decomp/kofxi/src/gfx.c`; pruebas en
`decomp/kofxi/tests/test_gfx.c` y en el test de integración contra el backend
real de la HAL.

## Struct `GfxTaState` (0x8C15CA80, mínimo 0x20 = 32 bytes) — confianza M

```c
struct GfxTaState {
    uint8_t unk_0x00[16];       // +0x00, sin mapear
    void   *pfnObjListOverflow; // +0x10, callback de gfx_ta_overflow_handler (0x1B)
    void   *pfnParamOverflow;   // +0x14, callback de gfx_ta_overflow_handler (0x1C)
    void   *pPvrDmaDescriptor;  // +0x18, cola/descriptor activo, fuente 0x11
    void   *pTaDescriptor;      // +0x1c, cola/descriptor activo, fuentes 0x12-0x19 y arg de overflow
};
```

Creado en Ghidra con 5 campos (32 bytes). El bloque `unk_0x00` es un relleno de tamaño
mínimo confirmado (no se leyó su contenido); el struct real podría ser más grande —
`gfx_list_transfer_complete` accede a `g_abGfxTaState` también en `+0x2e/+0x34/+0x3a`
(ring buffers de estadísticas), que no se incluyeron en el struct por falta de tiempo
para mapear el relleno intermedio (`+0x20` a `+0x2d`) con confianza.

## Auxiliares descubiertos, sin renombrar (fuera del alcance pedido)

### `FUN_8c028260` — probable watchdog de render, confianza M/B

Llamado por `gfx_vblank_in_handler` en cada vblank, antes del tramo común. Lee
`g_dwEorPending` (**el mismo flag que consume `gfx_end_of_render_handler`**) y, si está
puesto, decrementa un contador en `0x8C14BDB4`. Cuando ese contador llega a 0, **fuerza
una llamada a `gfx_end_of_render_handler`** como si el hardware hubiera señalado
End-of-Render. Hipótesis: recuperación ante un render que nunca completa (cuelgue de
GPU) — si no llega la IRQ real de EOR en N vblanks, se simula. Tras eso llama a
`FUN_8c043d14` incondicionalmente y, condicionalmente, itera sobre un array de 8 bytes en
`g_pGfxFrameScheduleTable+0x7d8` llamando a `FUN_8c041460` por entrada; al final
resetea su contador a un valor tomado de `g_pGfxFrameScheduleTable+0x82c` (un
"período de timeout" configurable). No se seiguió más por estar fuera del alcance de los
6 handlers pedidos.

### `FUN_8c0298a0` — probable scheduler de tareas por fase, confianza B

> **SUPERADO**: levantada como `gfx_frame_scheduler_run`; ver § Levantamiento
> del planificador de frame. `FUN_8c029924` no existe: es el pool que guarda
> la dirección de `gfx_frame_node_find_head` (`0x8C027F02`).

Llamado por `gfx_vblank_in_handler` (phase=1) y `gfx_end_of_render_handler` (phase=0)
como el primer jsr del tramo final compartido. Recorre una lista enlazada (obtenida de
`FUN_8c029924`, sin analizar) y, según un campo `nodo->+0x14` (valores vistos: 2, 4, 6),
llama a uno de tres manejadores (`0x8C0290A0`, `0x8C029360`, `0x8C0296A0`, ninguno
analizado). Maneja `SR`/`IMASK` como sección crítica alrededor del recorrido, igual
patrón que `registry_register_handler`. Es el segundo "bus de eventos de frame" en
paralelo a `gfx_frame_phase_dispatch` — ver más abajo.

## El patrón común, completo — qué necesitaría la HAL

Con las 6 funciones cerradas, el modelo de "evento de frame gráfico" queda así, de
extremo a extremo:

```
hardware (Holly)
  → SB_ISTNRM/ISTEXT/ISTERR (bit pendiente)
  → irq_dispatch_trampoline (VBR)                    [registry.md]
  → registry_dispatch_category (por categoría)        [registry.md]
  → gfx_irq_handler (ack de hardware + callback)       [registry.md]
  → uno de los 6 handlers de ESTA nota
       ├─ vblank/EOR/hblank/hazard → gfx_frame_phase_dispatch(phase_id)   [tabla en RAM, >=6 slots]
       ├─ vblank/EOR también       → FUN_8c0298a0(phase_id)              [lista enlazada]
       ├─ 9 fuentes de lista/DMA   → gfx_list_transfer_complete          [barrera + cola DMA]
       └─ 2 overflows del TA      → gfx_ta_overflow_handler              [callbacks directos]
```

Para que un port funcione sin reproducir Holly/PVR2 bit a bit, la HAL necesita ofrecer,
como mínimo:

1. **Un "reloj de fase de frame"**: algo que, en los momentos equivalentes a vblank-in,
   end-of-render, hblank-in y hazard-strip, invoque `gfx_frame_phase_dispatch(id)` (una
   vez la tabla de callbacks esté resuelta — ver § La tabla de fases; su contenido ya está leído, falta
   runtime para saber quién la rellena) y alimente el scheduler de `FUN_8c0298a0` para
   las fases 0 y 1.
2. **Una cola de "transferencias completadas de lista/DMA"**: el equivalente moderno de
   `gfx_list_transfer_complete` no necesita replicar el DMAC del SH-4 ni los registros
   `SB_PD*`/`SB_C2D*` de Holly — solo necesita, para cada una de las 9 fuentes, marcar el
   bit correspondiente en el descriptor activo (PVR-DMA o TA) y, cuando se cumpla la
   barrera de sincronización, disparar "arrancar próxima transferencia" como una
   operación lógica (memcpy/upload a la plataforma anfitriona) en vez de programar
   registros de DMA reales.
3. **Manejo de overflow del TA**: exponer los dos ganchos de `GfxTaState`
   (`pfnObjListOverflow`, `pfnParamOverflow`) como puntos de extensión — en el hardware
   real señalan que el juego generó más geometría de la que el TA puede procesar en un
   frame; un port probablemente quiere loggear/crecer buffers en vez de replicar el
   límite físico.
4. **El watchdog de render** (`FUN_8c028260`) sugiere que el juego ya contempla que un
   render puede no terminar a tiempo — vale la pena confirmar en runtime qué tan seguido
   se dispara antes de decidir si la HAL necesita un equivalente.

## Cambios aplicados en Ghidra

- Funciones **creadas** (no tenían límites): `gfx_list_transfer_complete` (`0x8C052CE0`,
  500 bytes), `gfx_ta_overflow_handler` (`0x8C052F88`, 58 bytes),
  `gfx_hblank_in_handler` (`0x8C026FE0`, 14 bytes), `gfx_hazard_strip_handler`
  (`0x8C026FEE`, 14 bytes).
- Rename: `FUN_8c0282c6`→`gfx_vblank_in_handler`, `FUN_8c028396`→
  `gfx_end_of_render_handler`, `FUN_8c052ce0`→`gfx_list_transfer_complete`,
  `FUN_8c052f88`→`gfx_ta_overflow_handler`, `FUN_8c026fe0`→`gfx_hblank_in_handler`,
  `FUN_8c026fee`→`gfx_hazard_strip_handler`, `FUN_8c043ca0`→`gfx_frame_phase_dispatch`.
- Prototipos aplicados a las 7 (6 handlers + `gfx_frame_phase_dispatch`).
- Plate comments extensos (algoritmo/hallazgos/confianza) en las 7, más en
  `FUN_8c028260` y `FUN_8c0298a0` (sin renombrar, solo comentario, confianza
  insuficiente para nombre).
- Struct `GfxTaState` creado (32 bytes, 5 campos).
- Globals nuevos (todos con `plate_comment` y nombre húngaro en Ghidra / canónico
  snake_case en esta nota):

| addr | nombre Ghidra | canónico | tipo |
|---|---|---|---|
| `0x8C14BD98` | `g_dwVblankPending` | `g_vblank_pending` | `uint` |
| `0x8C14BDA4` | `g_nVblankDeferCounter` | `g_vblank_defer_counter` | `int` |
| `0x8C14BDA0` | `g_pVblankCurrentEntry` | `g_vblank_current_entry` | `void *` |
| `0x8C14ABB4` | `g_dwVblankListThreshold` | `g_vblank_list_threshold` | `uint` |
| `0x8C14ABD8` | `g_dwVblankMaskSetFlag` | `g_vblank_mask_set_flag` | `uint` |
| `0x8C14ABCC` | `g_dwVblankPendingMaskSet` | `g_vblank_pending_mask_set` | `uint` |
| `0x8C14ABC0` | `g_dwVblankPendingMaskClear` | `g_vblank_pending_mask_clear` | `uint` |
| `0x8C14AB78` | `g_dwVblankCounter` | `g_vblank_counter` | `uint` |
| `0x8C14BD8C` | `g_dwEorPending` | `g_eor_pending` | `uint` |
| `0x8C14BD90` | `g_pEorCurrentEntry` | `g_eor_current_entry` | `void *` |
| `0x8C14BD94` | `g_pEorLastEntry` | `g_eor_last_entry` | `void *` |
| `0x8C14ABB0` | `g_dwEorListThreshold` | `g_eor_list_threshold` | `uint` |
| `0x8C14ABD4` | `g_dwEorMaskSetFlag` | `g_eor_mask_set_flag` | `uint` |
| `0x8C14ABC8` | `g_dwEorPendingMaskSet` | `g_eor_pending_mask_set` | `uint` |
| `0x8C14ABBC` | `g_dwEorPendingMaskClear` | `g_eor_pending_mask_clear` | `uint` |
| `0x8C14A238` | `g_pGfxFrameScheduleTable` | `g_gfx_frame_schedule_table` | `void *` |
| `0x8C15CA80` | `g_abGfxTaState` | `g_gfx_ta_state` | `GfxTaState` |
| `0x8C043CE0` | `g_pGfxFramePhaseCallbacks` | `g_gfx_frame_phase_callbacks` | puntero → tabla en **`0x8C148E74`** (BSS, ≥6 entradas de 8 B, poblada en runtime) |

- `save_program` corrido. `export_annotations.py kofxi` pendiente de ejecutar al cierre
  de esta sesión (ver convención).

## Qué queda abierto

1. **Quién rellena `g_gfx_frame_phase_callbacks`** (su contenido ya se leyó en
   runtime; falta el escritor
   con índices usados 0/1/2/4). Es la duda de mayor impacto: si nunca se rellena y
   vblank/hblank de verdad saltan a `jsr @0`, esto no puede ser el comportamiento real
   del juego shippeado — algo lo inicializa. Buscar candidatos por xrefs de escritura a
   `0x8C043CE0`.
2. **El struct del descriptor de `gfx_list_transfer_complete`** (el que apuntan
   `GfxTaState.pPvrDmaDescriptor`/`pTaDescriptor`) no se tipó formalmente — quedan
   ~16 offsets identificados por uso pero sin struct. Necesario antes de levantar esta
   función a C.
3. **`FUN_8c028260` (watchdog) y `FUN_8c0298a0` (scheduler de tareas)** — ambas centrales
   al mecanismo de fases de frame pero fuera del alcance de esta sesión. `FUN_8c0298a0`
   en particular parece ser el "otro" bus de eventos de frame (list-based en vez de
   table-based) y merece su propia sesión.
4. **El significado de `entry->+0x14` (8 en vblank, 6 en EOR)** y si hay una estructura
   `GfxListEvent` genérica reutilizada con offsets desplazados entre fuentes — no
   confirmado.
5. **`FUN_8c045860`, `FUN_8c0fc2cc`, `FUN_8c026500`, `FUN_8c043d14`, `FUN_8c041460`,
   `FUN_8c0290a0`, `FUN_8c029360`, `FUN_8c0296a0`, `FUN_8c029924`** — llamadas desde las
   funciones de esta nota, ninguna analizada.

## Hipótesis para confirmar en runtime (flycast)

1. Breakpoint de escritura sobre `0x8C043CE0`-`0x8C043CFF` (`g_gfx_frame_phase_callbacks`)
   para capturar quién y cuándo llena las entradas 1/2/3 — resolvería la duda #1 sin
   ambigüedad.
2. Breakpoint en `FUN_8c028260` con inspección de `0x8C14BDB4` (el contador del
   watchdog) y si alguna vez llega a 0 en una sesión de juego normal — confirmaría o
   descartaría la hipótesis de "recuperación de cuelgue de GPU".
3. Watchpoint sobre `g_abGfxTaState.pPvrDmaDescriptor`/`pTaDescriptor` (`0x8C15CA80+0x18`
   y `+0x1c`) para capturar la dirección real de los descriptores y poder mapear su
   struct completo por inspección directa de memoria.
4. Breakpoint en `gfx_ta_overflow_handler` — confirmaría si los overflows de TA ocurren
   alguna vez en un nivel real (podrían ser puramente defensivos y no dispararse nunca
   en gameplay normal).

## Levantamiento de `gfx_irq_handler` y `gfx_ta_overflow_handler` (2026-09-21)

Las dos en `decomp/kofxi/src/gfx.c`, tests en `test_gfx.c` y, en
`test_integration_host.c`, la **cadena de gráficos completa** contra el
backend real: `registry_register_handler(0x920, gfx_irq_handler, 0x10, 0x1E)`
→ bit 5 de `IML6NRM` → IRQ entregada → `registry_dispatch_category(0x950)` →
`gfx_irq_handler` (ACK en el backend) → `gfx_hblank_in_handler` → fase 2. Sólo
falta el trampolín para que no haya que hacer a mano ningún paso.

Lo que el ASM precisó respecto a lo anotado antes:

- **El estado en `0x8C148EF4 + 4` no es un flag "en interrupción"**: se
  guarda, se pone a 15, luego a `source_id`, y se restaura al salir. Es un
  marcador de fuente en curso que anida. El 15 se escribe en el delay slot
  del `bf/s`, así que pasa incluso con `source_id <= 15`.
- **`source_id >= 32` cuelga la máquina** (`bra .` en 0x8C042B00, sin
  restaurar). En C: `hal_sh4_halt()`.
- **Entrada de callback por fuente**: `pfn` en `+0`, `arg` en `+8` (no `+4`);
  se lee `arg` antes que `pfn`. El callback recibe la *dirección* de
  `g_gfx_irq_last_source` (`0x8C149144`), que se escribe justo antes.
- **Tabla de ACK** (`0x8C121E84`, datos de la imagen): 16 entradas para las
  fuentes `0x10`–`0x1F`; las de `0x10` y `0x1F` tienen bits 0 (un ACK nulo).
  Se lee `bits` antes que `reg`.
- `gfx_irq_handler` devuelve `r0 = 0`, pero su único caller lo descarta: en C
  es `void(uint32_t)`, familia de la tabla de despacho que ya existía.
- `gfx_ta_overflow_handler` lee el descriptor del TA (`+0x1C`) siempre, en el
  delay slot, aunque la fuente no sea 0x1B ni 0x1C.

Infraestructura nueva: tercera familia de la tabla de despacho,
`int32_t(uint32_t, uint32_t)` (`kofxi_call_u32_u32`), que es la firma de los
callbacks por fuente. Con ella `gfx_hblank_in_handler` y
`gfx_hazard_strip_handler` pasan a ser despachables por dirección. Y
`SH4_DMAC_CHCR2` en `hal_regs.h`.

Mutation testing: 14 mutaciones, 13 muertas. La que sobrevive es escribir 14
en vez de 15 como marcador: el valor se sobrescribe antes de que nada lo lea,
salvo un callback que mire `+4`, y ninguno de los levantados lo hace.

## Levantamiento de `gfx_list_transfer_complete` (2026-09-21)

Con sus dos dependencias chicas: `gfx_pvr_read_reg` (`0x8C04070A`,
`return *(0xA05F8000 + offset)`, 14 call sites indirectos) y
`gfx_ta_capture_pointers` (`0x8C058A60`, guarda `TA_ITP_CURRENT` y
`TA_NEXT_OPB` en `dst+0x40/+0x44`). Las dos se renombraron en Ghidra.
`FUN_8c026500` (el planificador) sigue sin levantar: se declara en `gfx.h` y
los tests la definen, igual que `kofxi_main_coordinator`. Tests en
`test_gfx.c`.

Lo que el ASM corrige o añade a la descripción de arriba:

- **Hay una llamada que la nota no tenía**: las cinco fuentes de lista
  (`0x15`-`0x19`), después de marcar su bit, llaman a
  `gfx_ta_capture_pointers(desc->+0x30)`. `0x11`/`0x12`/`0x13` no; otra
  fuente no marca nada. O sea que `+0x30` se usa **como puntero** en ese
  camino y **como contador** en el de trabajo encolado: o el campo cambia de
  papel según la fase, o son descriptores distintos. Queda abierto.
- **`SB_PDTSEL` se escribe con 0**, no con la fuente.
- La fuente se lee dos veces, y `+0x1C` (esperado) también, en la barrera.
- **Canal 2**: `CHCR2` se lee (y se descarta), se pone a 0, `SAR2 = src`,
  `DMATCR2 = len >> 5` (unidades de 32 bytes), `CHCR2 = 0x12C1`,
  `DMAOR = 0x8201`, `SB_C2DSTAT = dst`, `SB_C2DLEN = len`, `SB_C2DST = 1`.
- **PVR-DMA**: `SB_PDAPRO = 0x6702007F`, luego `PDSTAP = dst`,
  `PDSTAR = src`, `PDLEN = len`, `PDDIR = +0x3C`, `PDTSEL = 0`, `PDEN = 1`,
  `PDST = 1`.
- Antes de arrancar, `src += +0x34`, `dst += +0x38`, `+0x30 -= 1` y
  `+0x1E = 0`: el descriptor describe una ráfaga de transferencias
  equiespaciadas.
- **Cierre**: retira del anillo `+0x20` de `GfxTaState` (tres anillos de
  32: pendientes en `+0x30/+0x36/+0x3C`, cabeza en `+0x2E/+0x34/+0x3A`,
  activo en `+0x20/+0x24/+0x28`), limpia `GfxTaState+0x1C` o `+0x18` según
  el bit 3 de las flags, y deja en `+0x24` el tiempo transcurrido
  `(t0 - TCNT0) * 128 / 100` — la misma escala que `timer_scale_ticks`.
  `+0x28` se pone a 0. Callback `+0x18` opcional con el descriptor, y
  `FUN_8c026500()`.

- **Pendiente**: `FUN_8c026500` pasa `gfx_ta_capture_pointers` como
  callback a `FUN_8c026260` (referencia de dato en 0x8C026506). El C la
  declara `void` porque su caller directo descarta el r0; cuando se levanten
  esas dos, confirmar que el camino por callback tampoco lo usa. Puede ser
  también la pista para el doble papel de `+0x30`.

Revisión de equivalencia: PASS las tres.

Mutation testing: 32 mutaciones, 32 muertas (una sobrevivía, `> 0` → `> 1`
en el contador; la mata el caso `COUNT == 1` que se añadió por eso).

## Levantamiento de los handlers de vblank y fin de render (2026-09-21)

`gfx_vblank_in_handler` y `gfx_end_of_render_handler`, en `src/gfx.c`, tests
en `test_gfx.c`. Con ellos están levantados **los 6 callbacks** de las 14
fuentes de IRQ gráficas. Sus tres callees siguen sin levantar y se declaran
en `gfx.h`, con stubs que registran cada llamada en orden:
`FUN_8c028260` (watchdog), `FUN_8c0298a0` (planificador por fase) y
`FUN_8c045860` (callback de fin de render).

Correcciones a la descripción de arriba, del ASM:

- **EoR llama a `FUN_8c045860` cuando `entry->+0x08 == 0`** (`tst r0,r0; bf`
  salta la llamada si NO es cero). La nota decía lo contrario.
- **Global nuevo `0x8C14BDC0`**: si no es cero, EoR se salta el umbral, las
  máscaras y el `+0x20 = -1`. En Ghidra `g_dwEorSkipMasks` ↔
  `g_eor_skip_masks`; la semántica no está confirmada.
- `0x8C14A238` no es un puntero global sino una **constante del pool**: la
  base de la tabla de planificación se usa directamente.
- El anillo de tiempos de EoR incrementa el índice **antes** de usarlo (usa
  el viejo), guarda `slot - TCNT0` y enmascara el índice con `& 7` en una
  relectura.
- El `1 << bit` de las máscaras es un `shad`: con `bit` negativo desplaza a
  la derecha y da 0. Replicado.
- La entrada en curso se relee de su global en cada uso.

Revisión de equivalencia: PASS las dos.

Mutation testing: 27 mutaciones, 27 muertas (tres sobrevivían por datos de
test que no distinguían el caso límite; corregidos).

## Levantamiento del watchdog de render (2026-09-21)

`gfx_render_watchdog` (`0x8C028260`, antes `FUN_8c028260`), con
`gfx_pvr_write_reg` (`0x8C040700`, ~150 call sites) y `gfx_pvr_reset_core`
(`0x8C043D14`, 6 callers). Las tres renombradas en Ghidra. `FUN_8c041460`
queda declarada sin levantar. Tests en `test_gfx.c`.

**La hipótesis de la sección `FUN_8c028260` queda confirmada en el flujo:**
mientras haya un fin de render pendiente, cada vblank baja el contador
`0x8C14BDB4`; al llegar exactamente a 0, el watchdog cuenta el disparo en
`sched+0x830`, fuerza `gfx_end_of_render_handler`, resetea el núcleo del PVR
(`SOFTRESET = 2`, luego 0), llama a `FUN_8c041460` con las dos entradas de
`sched+0x7D8` salvo que el período `sched+0x82C` sea 1, y recarga el contador
con ese período. Es recuperación ante un render colgado. Lo que no se sabe
sin runtime es cada cuánto dispara en la práctica.

- `FUN_8c043d14` era un reset del núcleo del PVR, no algo del planificador.
  La vecina `0x8C043D28` hace lo mismo con 7 (TA + núcleo + SDRAM), pero no
  tiene referencias ni función en Ghidra.
- El test de vblank ahora puede fijar el orden watchdog → planificador: con
  el watchdog a punto de disparar, el `FUN_8c0298a0(0)` del fin de render
  forzado queda antes que el `FUN_8c0298a0(1)` del propio vblank.

Revisión de equivalencia: PASS las tres.

Mutation testing: 13 mutaciones, 13 muertas (una sobrevivía, `!= 0` → `> 1`;
la mata el caso de contador 2 → 1 que se añadió).

## Levantamiento del planificador de frame (2026-09-21)

`gfx_frame_scheduler_run` (`0x8C0298A0`, antes `FUN_8c0298a0`) con tres
helpers: `gfx_frame_node_find_head` (`0x8C027F02`),
`gfx_frame_node_retire_if_done` (`0x8C028F80`) y `gfx_frame_node_arm_vblank`
(`0x8C0296A0`). Las cuatro renombradas en Ghidra. Tests en `test_gfx.c`.
Siguen sin levantar: `FUN_8c0290a0` (estado 2), `FUN_8c029360` (estado 4),
`FUN_8c029740` (cierre), y `FUN_8c0418f6`/`FUN_8c040d20` (de `arm_vblank`).

### El modelo que sale de aquí

El "segundo bus de eventos de frame" era en realidad **el pipeline de frames
del render**. Hay 8 nodos de 0x230 bytes en `0x8C14ABDC`, enlazados en una
lista doble (`+0xC` anterior, `+0x10` siguiente, `+0` activo). Cada nodo
avanza por **estados** en `+0x14` hasta su estado final `+0x18`:

| estado | quién lo pone / lo consume |
|---|---|
| 2 | el planificador lo pasa a `gfx_frame_node_submit_lists`, que encola las listas y lo deja en 3 |
| 4 | `gfx_frame_node_start_render`, si no hay fin de render pendiente (con `+0x38`, sólo en vblank); arranca el render y lo deja en 5 |
| 5 | esperando el fin de render (entrada en curso, pendiente, watchdog cargado) |
| 6 | lo pone `gfx_end_of_render_handler`; el planificador, en vblank, arma el flip (`gfx_frame_node_arm_vblank`) |
| 7 | lo pone `gfx_frame_node_arm_vblank` |
| 8 | lo pone `gfx_vblank_in_handler` cuando se cumple el diferimiento |

Los estados impares no se despachan. Al llegar al estado final, el nodo se
retira: suelta sus tres bits (`+0x1C`, `+0x20`, `+0x24`), cada uno a su
familia de máscaras (una tercera familia en `0x8C14ABAC`..., la de fin de
render y la de vblank), y sale de la lista. O sea que los "bits de entrada"
que tocaban los dos handlers son **los bits del nodo**, y las tres familias
de máscaras llevan la cuenta de qué nodos están en qué fase.

Correcciones a la nota previa:

- `FUN_8c029924` no es una función: `0x8C029924` es el literal de pool con
  `0x8C027F02`. El mismo error de pool-por-función que ya salió dos veces.
- La búsqueda de cabeza **ignora la fase**: siempre devuelve el primer nodo
  activo sin anterior.
- La sección crítica (IMASK=0xF) sólo existe si hay cabeza de lista.

Revisión de equivalencia: PASS las cuatro.

Mutation testing: 30 mutaciones, 30 muertas (dos sobrevivían por falta del
caso bit 0 y del caso bit == umbral; añadidos).

## Levantamiento del estado 2: `gfx_frame_node_submit_lists` (2026-09-21)

`0x8C0290A0` (antes `FUN_8c0290a0`), renombrada en Ghidra. Tests en
`test_gfx.c`. Es la primera función levantada con un **array local en la
pila** y con una llamada de **seis argumentos** (dos por la pila).

Qué hace con un nodo en estado 2:

1. Reserva un slot (`FUN_8c0281ae`; con -1 no hace nada), lo prepara
   (`FUN_8c02809e`), guarda `0x8C14BD60[slot]` en `+0x3C` y el slot en
   `+0x20`, y pasa el nodo al **estado 3**.
2. Para cada lista (el contador es `0x8C14BDA8`), anota el tipo más alto
   presente en `+0x184[lista]` (bits 4..0).
3. Guarda TCNT0 en `0x8C14AB6C` (inicio del encolado).
4. Para cada lista y cada tipo presente, pide un manejador
   (`FUN_8c025f00(0)`) y encola con `FUN_8c044100(h, +0x3C,
   FUN_8c039dea(node[0x44 + 20·lista + 4·tipo]), node[0xE4 + ...], marca,
   1 << tipo)`. La marca es 1 en el primer tipo de la lista 0, 2 en el primer
   tipo de las demás y 0 en el resto. En el último tipo de cada lista
   registra un callback de fin con `FUN_8c0269a0`: `0x8C02848E` si es la
   última lista, `0x8C028920` si no. Después llama a `FUN_8c043ea0(h, lista)`.
   Siempre cierra con `FUN_8c026640(h)`.

**Los cinco tipos son las cinco listas del Tile Accelerator** (opaca,
volumen opaco, translúcida, volumen translúcido, punch-through), así que esto
es el encolado de las listas de display de un frame. Encaja con lo que se
sabía por el otro lado: `gfx_list_transfer_complete` marca el fin de cada
lista por separado, y el callback de "última lista" (`0x8C02848E`) está justo
después de `gfx_end_of_render_handler`.

Decisión del port: el array local tiene sitio para 8 listas en el marco del
original. Con más, el original escribiría encima de sus registros guardados;
aquí se llama a `hal_sh4_halt()` en el punto exacto de esa escritura.

Siguen sin levantar sus 8 callees; los stubs registran los seis argumentos de
`FUN_8c044100`, así que el test fija la secuencia completa de llamadas para
dos listas.

Revisión de equivalencia: PASS (incluido el paso de argumentos por la pila y
el punto del `hal_sh4_halt()`).

Mutation testing: 17 mutaciones, 17 muertas.

## Levantamiento del cierre del planificador (2026-09-21)

`gfx_frame_scheduler_finish` (`0x8C029740`, antes `FUN_8c029740`),
renombrada en Ghidra. Tests en `test_gfx.c`.

**Explica para qué sirve el global `0x8C14BDC0`** (`g_eor_skip_masks`): con
él puesto, `gfx_end_of_render_handler` no toca las máscaras, y este cierre
las hace después, desde el planificador en la fase de vblank. Si en esa
pasada se despachó algo, suelta el bit `+0x20` de la última entrada de fin
de render. Si no, suelta el bit `+0x24` de la entrada en curso y otro que
alterna entre 2 y 3 (`((+0x28 + 1) & 1) + 2`) en la familia de vblank, baja el
vblank pendiente y salta de cola a `FUN_8c029360` (el handler de estado 4)
con esa entrada. O sea que en ese modo el estado 4 se reintenta desde el
vblank sin esperar a otro fin de render.

Efecto en los tests: el cierre ya no sirve de marca de fase (con el modo
apagado no hace nada). La marca pasa a ser un par de nodos inertes: uno en
estado 2 sin slot (registra `FUN_8c0281ae` en cada pasada) y otro en estado 4
con `+0x38` (registra `FUN_8c029360` sólo en la fase 1).

Revisión de equivalencia: PASS.

Mutation testing: 16 mutaciones, 16 muertas.

## Levantamiento del estado 4: `gfx_frame_node_start_render` (2026-09-21)

`0x8C029360` (antes `FUN_8c029360`), renombrada en Ghidra. Tests en
`test_gfx.c`. Con ella están levantados **todos los despachos del
planificador** (estados 2, 4 y 6) y su cierre.

Arranca el render de un nodo. Devuelve 0 si lo arrancó y `0xEEEE` si no (el
valor por defecto de `r9`, un literal del pool); el planificador cuenta el 0
como despachado. Al arrancar, el nodo pasa al **estado 5**: queda como
entrada en curso de fin de render, con el fin de render pendiente y el
watchdog cargado con el período (camino A) o período + 10 (camino B). Ese
es el estado del que lo saca `gfx_end_of_render_handler` (→ 6).

- **Prefijo**: `FUN_8c026b18(node)`, `FUN_8c0452e0()`; si `+0x1C8`, copia el
  float de `+0x1E4` a `0x8C14BDC4+0x10` (el `fmov.s` es sólo una copia de
  32 bits), `FUN_8c043a00(node + 0x1CC)` y marca dos flags en
  `0x8C14BDC4+8/+0xC`, con el bit 0 de `0x8C14BDC4` puesto durante la
  operación.
- **Camino A** (`+0x08` != 0): no arranca si `FUN_8c028040(+0x28)` lo
  impide o si `+0x28` ya es el argumento de vblank en curso (compuertas que
  se saltan si el umbral de vblank es 1). Si arranca: reset del núcleo del
  PVR con período 1, `+0x40 = 0x8C14BD68[+0x28]`, `+0x24 = +0x28`, el bit
  `+0x24` va a la máscara de *clear* de vblank (por OR, con el flag puesto
  durante la escritura), una cadena de configuración, y con `+0x08 == 2` y
  el modo B apagado registra el callback `0x8C0292E0`. Con el modo A pide un
  id (`FUN_8c0266a0`) que guarda en `0x8C14BD78[+0x28]` y en `+0x34`.
- **Camino B** (`+0x08` == 0): la misma idea con los tamaños de un
  descriptor `p = +0x40`.

Ambos caminos dejan una marca de TCNT0 en el anillo de tiempos del fin de
render, en el slot actual, sin avanzar el índice: el fin de render calcula
después `slot - TCNT0`, que es la duración del render.

Revisión de equivalencia: PASS. Pendiente: `FUN_8c0452e0` y `FUN_8c0266a0`
se llaman con el `r4` que dejó la llamada anterior; se declaran sin
argumentos hasta levantarlas.

Mutation testing: 32 mutaciones, 32 muertas (dos sobrevivían: el bit 0
puesto y quitado, que sólo se ve contando escrituras, y el reset del camino
B con período 1; cubiertos).

## Levantamiento de `gfx_ta_list_desc_init` (2026-09-21)

`0x8C044100` (antes `FUN_8c044100`), renombrada en Ghidra. Es el "encolar" de
`gfx_frame_node_submit_lists`, y resultó ser la pieza que une ese encolado con
`gfx_list_transfer_complete`: rellena **el mismo descriptor de
transferencia** que aquél consume.

| campo | valor |
|---|---|
| `+0x30` | el `+0x3C` del nodo (el "count" del descriptor) |
| `+0x10` | origen (lo que devuelve `FUN_8c039dea`) |
| `+0x14` | `0x10000000`, **el FIFO de polígonos del TA** |
| `+0x0C` | longitud |
| `+0x08` | la marca 0/1/2 del encolado |
| `+0x04` | 9: el bit 3 elige el canal 2 del DMAC |
| `+0x1C` | tipo \| `0x8000` (máscara esperada) |
| `+0x1E` | 0 (avisos recibidos) |

La máscara esperada pide **dos** avisos: `0x8000` es el bit que
`gfx_list_transfer_complete` pone al terminar el ch2-DMA (fuente `0x12`), y
el bit de tipo es el que pone al llegar el fin de esa lista en el TA
(`0x19` opaca → 1 ... `0x15` punch-through → `0x10`). O sea: cada lista se
envía al TA por DMA, y el descriptor sólo se da por terminado cuando han
llegado el fin del DMA **y** la confirmación del TA de que procesó esa lista.

Esto también aclara el doble papel de `+0x30` que quedó abierto: en las
transferencias de lista lleva el `+0x3C` del nodo, que
`gfx_list_transfer_complete` usa como destino de `gfx_ta_capture_pointers`.

Revisión de equivalencia: PASS (incluido el paso de los argumentos 5 y 6 por
la pila desde `gfx_frame_node_submit_lists`).

Mutation testing: 9 mutaciones, 8 muertas; la restante es equivalente (un OR
por encima de 16 bits que se trunca igual al escribir).

## Levantamiento de los auxiliares del encolado (2026-09-21)

Ocho funciones pequeñas que `gfx_frame_node_submit_lists` tenía como stubs.
Con ellas, el encolado de un frame ya no depende de nada sin levantar salvo
`FUN_8c0281ae` (reserva el slot) y el planificador de transferencias
`FUN_8c026500`. Renombradas en Ghidra; tests en `test_gfx.c`.

**El ciclo de vida de un descriptor de transferencia** (el mismo que consume
`gfx_list_transfer_complete`) queda cerrado:

| paso | función | `+0x28` | efecto |
|---|---|---|---|
| reservar | `gfx_ta_desc_alloc(anillo)` | 1 | descriptor a cero, `+0x20` = anillo, `+0x00` = id |
| rellenar | `gfx_ta_list_desc_init`, `gfx_ta_desc_set_callback` (`+0x18`), `gfx_ta_desc_set_list` (`+0x2C`) | 1 | |
| enviar | `gfx_ta_desc_submit` | 2 | llama al planificador `FUN_8c026500` |
| cerrar | `gfx_list_transfer_complete` | 0 | retira del anillo |

- **`GfxTaState` es también el pool de descriptores.** Tres anillos de 32
  descriptores de 0x40 B: el anillo `n` empieza en `+0x40 + n·0x800`, con el
  índice de asignación en `+0x2C + 6n` y los pendientes (s16) en `+0x30 + 6n`.
  Los índices `+0x2E/+0x34/+0x3A` que ya conocíamos son las **cabezas de
  retirada**; estos son las de asignación. Ya se puede completar el struct
  hasta `+0x1040 + 0x800`.
- **`GfxTaState+0x04`** es el siguiente id de descriptor (sube desde 1 y da la
  vuelta a 1 en `0x80000000`); **`+0x08`** es la profundidad de la sección
  crítica de construcción y **`+0x0C`** el IMASK guardado. `alloc` abre la
  sección (IMASK=0xF) y `submit` la cierra; con anidamiento sólo el último
  restaura. Si `alloc` falla, deshace su propia contabilidad.
- Quirks conservados: el anillo lleno se decide con `cmp/ge` **con signo**
  (un contador `0x8000` cuenta como negativo y deja pasar); el índice de
  asignación se usa **antes** de enmascararlo con 0x1F y con `exts.w`; `alloc`
  lee SR dos veces al entrar y una al fallar, `submit` una.
- `gfx_dma_src_translate` (`0x8C039DEA`): `(a & 0xFFFFFF) | base`, con base
  `0x10000000` para `a >= 0xE1000000` (sin signo) y `0x8C000000` para el
  resto. Confianza M en el *porqué* del umbral.
- `gfx_slot_arm_mask` (`0x8C02809E`): mismo patrón de "flag puesto sólo
  durante la escritura" que las familias de máscaras. El global `0x8C14BDBC`
  que alterna con el modo puesto también lo lee `FUN_8c0281ae`: parece la
  paridad del slot. Pendiente al levantar esa.
- `gfx_pvr_read_field` (`0x8C0266A0`) es `(SPG_STATUS >> 10) & 1` y **no toma
  argumentos**: resuelve la duda anotada en `gfx_frame_node_start_render`.
  Sólo queda pendiente `FUN_8c0452e0`.
- `gfx_mem_zero` (`0x8C040694`) no es libc: está entre los helpers del PVR.
  Deja además fr0/fr1 a 0.0 (camino de 8 bytes); son caller-saved y el C no lo
  modela. `len == 0` se desbordaría en el original; el C llama a
  `hal_sh4_halt()` y **ese camino no tiene test** (la stub sale del proceso).

Cambios en los tests: los de `gfx_frame_node_submit_lists` se reescribieron
(ya no hay marcas de stub por cada auxiliar: se comprueba el contenido de los
descriptores, los contadores del anillo, el IMASK y la máscara) y
`gfx_frame_node_start_render` (camino A) siembra `SPG_STATUS` en vez de un
valor de stub. La stub gana `kofxi_stub_watch_write32`, que registra los
valores escritos a una dirección: hace observable el flag transitorio.

Revisión de equivalencia: PASS las ocho.

Mutation testing: 78 mutaciones, 78 muertas (6 sobrevivían al principio: IMASK
guardado con un patrón demasiado simétrico, el caso índice 15 → 16 y el valor
transitorio del flag; cubiertos).

## Levantamiento del planificador de transferencias (2026-09-21)

`gfx_ta_xfer_schedule` (`0x8C026500`) y `gfx_ta_xfer_start` (`0x8C026260`),
renombradas en Ghidra. Cierran el ciclo de los descriptores: `submit` y
`gfx_list_transfer_complete` las llaman, y ahora el DMA del TA se arranca
desde código levantado. Ya no hay stub de `FUN_8c026500` en los tests.

**`gfx_ta_xfer_schedule`**: con la sección de construcción abierta
(`GfxTaState+8 != 0`) devuelve `0x102`. Si no, recorre los tres anillos y en
cada uno con pendientes (s16 `> 0`) y sin activo toma la cabeza de
retirada. El canal que necesita sale del bit 3 de `desc+4`: con él el TA
(puntero en `GfxTaState+0x1C`), sin él el PVR-DMA (`+0x18`); si está libre
lo anota, marca el activo del anillo (`+0x20/+0x24/+0x28`) y arranca.

- **Los anillos 0 y 1 son un if/else**, no una secuencia: el 1 sólo se mira
  si el 0 no es elegible (sin pendientes o con activo). Si el 0 es elegible se
  procese o no (canal ocupado), el ASM salta directo al anillo 2
  (`0x8C026556` y `0x8C02655C`). El anillo 2 se mira siempre. Esto lo cazó la
  revisión de equivalencia (mi primera versión los recorría en bucle y podía
  arrancar dos descriptores por llamada).
- **Lecturas de canal**: los anillos 0 y 1 usan los punteros de `+0x1C`/`+0x18`
  leídos al entrar (`r6`/`r5`; el de `+0x18` en el delay slot del primer
  `bf/s`, o sea siempre) y el 2 los relee. Como el 1 sólo corre si el 0 no
  escribió nada, esas lecturas nunca están desactualizadas: es un artefacto
  del compilador y sólo cambia el número de lecturas, que el C conserva.

**`gfx_ta_xfer_start`**: según `desc->+0x08`:

| modo | qué arranca |
|---|---|
| 0 | canal 2 del DMAC |
| 1, 2 | `FUN_8c044320` / `FUN_8c040e20` con `+0x30` y luego el canal 2 |
| 3 | YUV: `SOFTRESET` 1 y 0, `TA_YUV_TEX_CTRL = +0x34`, `TA_YUV_TEX_BASE = +0x30`, canal 2 |
| 4 | canal 2 si `desc+4` bit 3; si no PVR-DMA con `PDDIR = +0x3C` |
| 5, 6, 7 | PVR-DMA con `PDDIR = +0x30` |
| otro | nada |

Siempre acaba con `+0x24 = TCNT0` y `+0x28 = 3` (en curso). Con esto el modo
que `gfx_ta_list_desc_init` deja en `+0x08` (la "marca" 0/1/2) tiene sentido:
1 = primera lista de la lista 0, 2 = primera de las demás (las dos llaman a
una rutina de preparación con el valor del slot), 0 = el resto; el 4 es el de
la ráfaga que `gfx_list_transfer_complete` va encadenando. `+0x30` cambia de
papel según el modo (argumento, base YUV, dirección de PDDIR, cuenta de la
ráfaga): resuelve el "doble papel" que quedaba abierto.

**Corrección a una nota vieja**: la referencia de dato a
`gfx_ta_capture_pointers` en `0x8C026506` no es un puntero, es el opcode
`mov.l r12,@-r15` (otro literal de pool mal leído, ver COMO_RETOMAR §7). Nadie
pasa esa función como callback. El caso B (`PENDIENTE`) queda cerrado.

**Registros**: los del DMAC, `SB_C2D*` y `SB_PD*` son los mismos de
`gfx_list_transfer_complete`; el modo 3 usa además `TA_YUV_TEX_BASE` (`0x148`)
y `TA_YUV_TEX_CTRL` (`0x14C`).

Cambios en los tests: la stub de `FUN_8c026500` desaparece (y con ella
`gfx_scheduler_calls`). Donde los tests contaban llamadas al planificador se
planta un descriptor listo en el anillo 2 (modo 99) y se mira si lo tomó
(`sched_arm`/`sched_ran`). Los de `submit_lists` comprueban ahora la
transferencia real (rutina de preparación del modo 1, secuencia del canal 2,
descriptor en curso). Nuevos: todos los modos de `gfx_ta_xfer_start` con su
secuencia MMIO el if/else de los anillos 0/1, la relectura del anillo 2 y el
volumen de lecturas.

Mutation testing: 67 mutaciones, 66 muertas; la restante es equivalente
(marcar el anillo 1 como "elegible" no cambia nada, nadie lo lee después).

Revisión de equivalencia: `gfx_ta_xfer_start` PASS a la primera;
`gfx_ta_xfer_schedule` NEEDS CHANGES (el if/else de arriba), corregida y
cubierta con tests.

## Levantamiento de la reserva de slots (2026-09-21)

`gfx_slot_alloc` (`0x8C0281AE`) y `gfx_vblank_slot_busy` (`0x8C028040`),
renombradas en Ghidra. Con ellas se entiende el sistema de **máscaras de
slots** que llevaban tres tandas rondando:

- Hay **dos familias**, la de fin de render (`0x8C14ABBC` uso, `0x8C14ABC8`
  pendiente, flag `0x8C14ABD4`) y la de vblank (`0x8C14ABC0` uso,
  `0x8C14ABCC` pendiente, flag `0x8C14ABD8`). En el código levantado las
  constantes se llaman `..._MASK_CLEAR` y `..._MASK_SET`; **la de "clear" es
  en realidad la máscara de slots en uso** (bit puesto = ocupado) y la de "set"
  la de **bits pendientes de liberar**.
- **Aplicar la pendiente** (patrón común a las dos funciones): si la de "set"
  no es 0, se pone a 0 y esos bits se quitan de la de uso, con el flag puesto
  sólo durante la escritura. Es lo que hacen `gfx_slot_alloc` (EOR) y
  `gfx_vblank_slot_busy` (vblank) antes de mirar.
- `gfx_slot_alloc` busca un slot libre: el primero por debajo del umbral
  `0x8C14ABB0`; con el modo `0x8C14BDC0` puesto el único candidato es el 0/1 de
  `0x8C14BDBC` (que `gfx_slot_arm_mask` alterna): un **doble buffer** de dos
  slots. Devuelve -1 si no hay. `gfx_slot_arm_mask` es la otra mitad: marca el
  slot como ocupado.
- `gfx_vblank_slot_busy(slot)` es `(uso >> slot) & 1` con la semántica exacta
  de `shld` (cuenta negativa = derecha lógica; 32 da 0). Es la compuerta de
  `gfx_frame_node_start_render`: con el slot ocupado no arranca.
- **Efecto sobre los handlers**: como el planificador (que corre en fase 1)
  pasa por la compuerta, `gfx_vblank_in_handler` deja la máscara pendiente de
  vblank **ya aplicada** al salir. Es una diferencia observable respecto a lo
  que asumían los tests viejos.

El argumento que `gfx_frame_node_submit_lists` pasa a `FUN_8c0281ae` en `r4` no
se usa (la primera instrucción lo pisa): la función es `void`.

Cambios en los tests: las stubs de las dos desaparecen. Las marcas de fase
que se apoyaban en ellas (nodos inertes) ahora son **marcas por lectura**:
`kofxi_stub_mark_reads32(addr, tag)` deja una entrada en el log por cada
`read32` de `addr`, y el recorrido del planificador lee el `next` de cada
nodo exactamente una vez por pasada. Así se conserva el orden respecto a las
llamadas sin levantar. La compuerta se controla con bits reales de la máscara
de vblank.

Mutation testing: 36 mutaciones, 33 muertas; las 3 restantes son
equivalentes (`1u << slot` frente a `shad` para slot >= 0; `value << count`
sin enmascarar, mismo comportamiento en aarch64; y dos constantes con el mismo
offset 0x28).

## Levantamiento de los contextos de gráficos y la pantalla (2026-09-21)

Siete funciones pequeñas que `gfx_frame_node_start_render` y
`gfx_frame_node_arm_vblank` tenían como stubs. Todas renombradas en Ghidra.

**Los contextos.** `0x8C14BD60[slot]` (lo que `gfx_frame_node_submit_lists`
guarda en `node+0x3C`) **es un puntero a un contexto de gráficos**, una
entrada de la tabla en `0x8C15B1BC` (cuenta en `+0x0C`, entradas de 0x8C bytes
desde `+0x18`). `gfx_ctx_valid` comprueba que un puntero es una de esas
entradas. Cada contexto lleva en `+0x88` un puntero a un **bloque sombra** de
registros de configuración y en `+0x14` un callback. Todos los setters
devuelven 0, o `0xEEEE` (el mismo valor que el "no arrancó" de
`start_render`) si el contexto no es válido:

| función | efecto |
|---|---|
| `gfx_ctx_set_bit3(ctx, on)` | bit 3 de `shadow+0x04` |
| `gfx_ctx_set_pair_a/b(ctx, low, high)` | `shadow+0x14` / `+0x18` = `(high&0x7FF)<<16 \| (low&0x7FF)`: dos campos de 11 bits |
| `gfx_ctx_set_callback(ctx, cb)` | `ctx+0x14 = cb` (en el contexto, no en la sombra); 0xEEEE también con `cb == 0` |
| `gfx_ctx_set_mode(ctx, high)` | bits 17-18 de `shadow+0x24`: se borran, se pone el 17 y con `high` el 18 |

Por los argumentos que reciben desde `start_render` (`CFG_1A4/1AC` y
`1A8/1B0` menos 1; `p+0xC-1` y `p+0x10-1` en el camino B) los pares son
rangos de ventana, y `set_mode` recibe el número de campo del entrelazado
(`gfx_pvr_read_field`). Sin confirmar (confianza M): el nombre de cada campo
del bloque sombra.

**`gfx_display_update(blank)`** (`0x8C040D20`) reescribe `VO_CONTROL` (0xE8)
con `FB_R_CTRL` (0x44) apagado mientras dura el cambio: escribe 0x44 con el
bit 0 fuera, escribe 0xE8 con la sombra `0x8C148AEC` (más el bit 3 si
`blank == 1`) y restaura 0x44. Sólo lo llaman `start_render` (camino B) y
`arm_vblank`, con 0, cuando el flag de refresco estaba puesto.

Cambios en los tests: `start_setup` planta un contexto válido (tabla, bloque
sombra) y los tests del estado 4 comprueban ahora los **efectos en la
sombra** (`+0x04`, `+0x14`, `+0x18`, `+0x24`, y el callback en el contexto)
en vez de los argumentos de las llamadas. La stub añade
`kofxi_stub_watch_write32` (ya existía) para ver los valores intermedios de
`gfx_ctx_set_mode`.

Mutation testing: 51 mutaciones, 49 muertas (más una que sobrevivía, el valor
intermedio del borrado de bits, cubierta con la vigilancia de escrituras); las
restantes son equivalentes (`|` frente a `+` en campos que no se solapan).

Revisión de equivalencia: PASS las siete.

## Levantamiento de la niebla y de dos campos por tabla (2026-09-21)

`gfx_fog_table_upload` (`0x8C04526E`), `gfx_fog_flush` (`0x8C0452E0`),
`gfx_ctx_set_low3` (`0x8C045860`) y `gfx_ctx_set_low16` (`0x8C044160`),
renombradas en Ghidra.

- **Niebla.** `0x8C148E40` son banderas de trabajo pendiente y detrás hay los
  valores a volcar: `+4` a `FOG_COL_VERT` (0xB4), `+8` a `FOG_COL_RAM` (0xB0),
  `+0xC` a `FOG_DENSITY` (0xB8) y una tabla de 128 palabras en `0x8C148C40`
  que sube a `FOG_TABLE` (0x200). `gfx_fog_flush` es el prefijo de
  `gfx_frame_node_start_render` (el "FUN_8c0452e0" que se llamaba sin cargar
  `r4`: **no toma argumentos**, pendiente cerrado). Las banderas son bit 2 =
  tabla, 3 = COL_VERT, 0 = COL_RAM, 1 = DENSITY, y se procesan en ese orden.
- **`gfx_ctx_set_low3`** (`0x8C045860`) es la "llamada opcional de fin de
  render" de `gfx_end_of_render_handler` (`entry+0x3C`, `sched+0x18`) y
  también se usa en `start_render` (camino B): la misma función con otros
  argumentos. Escribe los bits 0-2 de `shadow+0x04`.
- **`gfx_ctx_set_low16`** (`0x8C044160`) pone los 16 bits bajos de
  `shadow+0x24` (los bits 17-18 son de `gfx_ctx_set_mode`) con una tabla de 35
  valores por `braf`. **Ojo: el export de Ghidra no la trae.** La tabla de
  saltos y los 35 bloques de destino quedan fuera del cuerpo de la función en
  Ghidra, así que el `.asm` exportado se corta en el `braf`. Hubo que
  desensamblar la imagen (`scripts/sh4_disasm.py`) y decodificar los words
  relativos a la instrucción `braf` (destino = `0x8C0441BE + 4 + word`). Es
  un caso más de la trampa 2 de `COMO_RETOMAR.md` (lo que Ghidra no ve).

Cambios en los tests: la marca de fase B del planificador pierde una entrada
(sólo `026B18`); el callback de fin de render se comprueba ahora por su
efecto en la sombra y por el **orden** de su escritura, con
`watch_seq` (nuevo en la stub: `mem_write_seq` tras cada escritura
vigilada). La stub sube el registro de MMIO de 64 a 256 eventos para poder
comprobar las 128 escrituras de la tabla de niebla.

Mutation testing: 60 mutaciones, 60 muertas (una por BUILD-FAIL de valor sin
usar, cubierta por sus vecinas). Revisión de equivalencia: PASS las cuatro.

## Levantamiento de las rutinas de preparación del TA (2026-09-21)

`gfx_ta_ctx_list_init` (`0x8C044320`) y `gfx_ta_ctx_list_cont`
(`0x8C040E20`), renombradas en Ghidra. Son las dos "rutinas de preparación"
que `gfx_ta_xfer_start` llama en los modos 1 y 2 con `desc+0x30`, y ese
campo era **un contexto de gráficos** (el valor de `0x8C14BD60[slot]`).

- **Un contexto lleva la imagen de los registros del TA**:
  `+0x20/+0x28/+0x2C/+0x30/+0x34/+0x38/+0x48` son `TA_ISP_BASE`,
  `TA_OL_BASE`, `TA_ISP_LIMIT`, `TA_OL_LIMIT`, `TA_NEXT_OPB_INIT`,
  `TA_GLOB_TILE_CLIP` y `TA_ALLOC_CTRL`. `+0x10` cuenta las continuaciones.
- `list_init` hace el reset del TA, vuelca esa imagen y dispara
  `TA_LIST_INIT = 0x80000000`; `list_cont` avanza `ctx+0x10` y usa la pareja
  `(ALLOC_CTRL, OL_BASE)` de `ctx+0x48+8n` con `TA_LIST_CONT = 0x80000000`, y
  **sale por un salto de cola** a `gfx_pvr_read_reg(0x144)`, o sea que
  devuelve la lectura de `TA_LIST_INIT` (los callers la descartan).
- Con esto **cada lista del frame** queda así: `gfx_ta_list_desc_init`
  (marca 1 = primera lista de la lista 0 → `list_init`; marca 2 = primera de
  las demás → `list_cont`; 0 = el resto) → `gfx_ta_xfer_start` → DMA al FIFO
  del TA. El cuadro completo de un frame ya se lee de principio a fin.

Cambios en los tests: `submit_lists` usa un contexto válido como valor de
slot y comprueba la secuencia MMIO real (TCNT0, 10 escrituras del TA, la
relectura y luego el canal 2). Los modos 1 y 2 de `gfx_ta_xfer_start` se
prueban con contexto no válido (la preparación no hace nada y el DMA
arranca igual) y con contexto válido (la preparación va delante).

Mutation testing: 31 mutaciones, 31 muertas. Revisión de equivalencia: PASS.

## Levantamiento de `gfx_render_start` y `gfx_fb_set_sof` (2026-09-21)

- **`gfx_render_start(ctx, target)`** (`0x8C0444E0`) es el que lanza el render
  de un frame: vuelca a los registros del PVR la configuración del bloque
  sombra del contexto (región, parámetros, scaler, escritura del framebuffer,
  fondo, clips) y el framebuffer de destino (`target+0x2C` = ancho de línea,
  `+0x1C` = dirección VRAM), y escribe `STARTRENDER = 1`. Si el campo bajo de
  `shadow+0x24` (el que pone `gfx_ctx_set_low16`) ya no coincide con el último
  guardado (`0x8C15B1BC + 0x3B4`, dentro de la propia tabla de contextos),
  hace antes `gfx_pvr_reset_core`. Con `0x8C148B48 == 0` escribe también
  `FB_W_SOF1`.
- **`gfx_fb_set_sof(a, b)`** (`0x8C0418F6`) fija dónde lee el PVR el
  framebuffer para el vídeo (`FB_R_SOF1/2`): con la dirección de dos
  framebuffers (uno por campo) o con uno solo más los desfases
  `0x8C148B24/28`. La elección depende del modo `0x8C148B48` y de
  `0x8C148A90`; con el modo 1 escribe también las de escritura.
  `gfx_frame_node_arm_vblank` la llama con el argumento de presentación.
  (La cadena de saltos del ASM tiene un `tst r6,r6` con `r6 = 1` que lo hace
  incondicional: el caso "bit 0 apagado y `& 0x2C == 0x20`" va siempre al
  camino de dos framebuffers.)
- Con estas dos, **`gfx_frame_node_start_render` queda con sólo cuatro
  llamadas sin levantar**: `FUN_8c026b18`, `FUN_8c043a00`, `FUN_8c04108a` y
  `FUN_8c047760` (más `FUN_8c0443e0` del camino B).

Cambios en los tests: `start_render` planta un destino de render y comprueba
los 12 registros de `gfx_render_start` (con la secuencia MMIO y sus valores);
`arm_vblank` planta framebuffers y comprueba `FB_R_SOF*` y `FB_W_SOF*`.

Mutation testing: 51 mutaciones, todas muertas (dos se rehicieron porque
rompían el build: una equivalente al cubrir bit 0 con `0x20`, cubierta con los
casos `0x21/0x23/0x31`). Revisión de equivalencia: PASS las dos.

## Levantamiento de `gfx_render_start_at` y `gfx_render_state_apply` (2026-09-21)

- **`gfx_render_start_at(ctx, vram_addr, width)`** (`0x8C0443E0`) es el
  arranque de render del **camino B** de `start_render`. Comparte con
  `gfx_render_start` la caché del campo bajo de `shadow+0x24` y las nueve
  primeras escrituras de registros (ahora un helper, `gfx_render_program`);
  cambia el destino: `FB_W_LINESTRIDE = (width << 4) >> 6` (aritmética de 32
  bits, se pierden los 4 bits altos) y `FB_W_SOF1 = vram_addr + 0x1000000`
  (el alias de 64 bits de la VRAM). Sólo funciona con el modo de framebuffer
  `0x8C148B48 == 0`: con otro devuelve 0xEEEE.
- **`gfx_render_state_apply(count, ctx)`** (`0x8C047760`) aplica el **estado
  de render pendiente** de `0x8C14BDC4` (el mismo bloque que ya usaba el
  prefijo de niebla): `+0` máscara de bloqueo, `+4` cambios pendientes (se
  bajan a 0 y se enmascaran con `~bloqueo`), `+8+4n` banderas por slot y
  `+0x10`, `+0x78..+0x98` valores. Cada bit dispara una rutina sin levantar
  (siete distintas, más la del bit 0 de las banderas y el bucle del 0x80, que
  recorre las dos palabras de `sched+0x7D8`). El bloque `0x8C14BDC4` es una **cola de cambios
  de estado de render**: quien quiere cambiar algo deja el valor y el bit, y
  esto lo vuelca al arrancar el frame. Es lo que quedaba del "arranque de
  render" de `start_render`.
- Sin levantar: sus nueve callees (`0x8C0537E0`, `0x8C043DA0`, `0x8C053880`,
  `0x8C053840`, `0x8C0539E0`, `0x8C053BC0`, `0x8C053BD8`, `0x8C0539A0`,
  `0x8C053A20`); los `float` se pasan como su patrón de 32 bits. **Pendiente**:
  `0x8C053880` se llama sin cargar `r4`.
- Con esto, `gfx_frame_node_start_render` sólo depende ya de `FUN_8c026b18`,
  `FUN_8c043a00` y `FUN_8c04108a`.

Cambios en los tests: la stub gana una **segunda marca por lectura**
(`kofxi_stub_mark2_reads32`) para comprobar el orden de dos lecturas
(`+0x80` antes que `+0x7C`); `start_render` (camino B) comprueba el bloque
MMIO de `gfx_render_start_at`.

**Lo que cazó la revisión**: el bucle del bit 0x80 no depende de `count`. En
`0x8C0477CC` el ASM hace `mov #0x8,r12`, reutilizando el registro que tenía
`count*4` como máscara del bit 8, y la cota del bucle (`cmp/hs r12,r13`) es
por tanto 8: **siempre dos vueltas**, las dos palabras de `sched+0x7D8`.
`count` sólo indexa las banderas del slot. Mi primera versión iteraba
`count` veces y los tests (que la copiaban) lo daban por bueno: los dos
errores se cubrían entre sí. Es el patrón de siempre: **un registro reutilizado
cambia el significado de una variable a mitad de función**, y sólo se ve
leyendo el ASM.

Mutation testing: 51 mutaciones, 50 muertas (más una cubierta con un caso
nuevo, el bit 1 de las banderas del slot); la restante es equivalente
(`w*16/64` es `(w<<4)>>6` en `uint32`) y las BUILD-FAIL de variable sin usar
están cubiertas por sus vecinas. Revisión de equivalencia:
`gfx_render_start_at` PASS; `gfx_render_state_apply` NEEDS CHANGES (la cota
del bucle), corregida y cubierta con tests.

## Levantamiento del volcado de paleta y de `gfx_mem_copy` (2026-09-21)

- **`gfx_palette_flush`** (`0x8C026B18`) es el primer paso de
  `gfx_frame_node_start_render` (el "FUN_8c026b18(node)": **no usa el
  argumento**, lo primero que hace es cargar `r4` con otra cosa). La paleta
  vive en una tabla sombra de 1024 palabras en `0x8C149228` y, justo detrás,
  las banderas de trabajo (`0x8C14A228`): bit 0 = `PAL_RAM_CTRL` (0x108) con
  el valor de `0x8C14A234`; bit 1 = subir las 1024 palabras a `0xA05F9000`;
  bit 2 (si no el 1) = subir sólo los **grupos de 16 entradas** marcados en
  dos máscaras de 32 bits (`0x8C14A22C` las entradas 0-511 y `0x8C14A230` las
  512-1023), y ponerlas a 0. Las banderas se releen en cada test y siempre
  acaban a 0. Es la contraparte de `gfx_fog_flush`: con este prefijo y el de
  niebla, `start_render` deja el PVR al día antes de programar el render.
- **`gfx_mem_copy`** (`0x8C040640`) es la hermana de `gfx_mem_zero`: copia con
  el acceso más ancho que permite la alineación de `dst | src | len` (8, 4, 2
  o 1), y `len == 0` desbordaría. Tiene **19 call sites** y sirve tanto para
  SDRAM como para la paleta del PVR, así que el C decide por dirección qué HAL
  usa cada lado: los alias de la SDRAM (`0x0C...`) van por `hal_mem`, todo lo
  demás por `hal_mmio`. El camino de 8 bytes (`fmov.s` con SZ=1) lee las dos
  mitades y luego las escribe.
- Con esto, **`gfx_frame_node_start_render` depende sólo de `FUN_8c043a00`
  y `FUN_8c04108a`**, además de las nueve rutinas de
  `gfx_render_state_apply`.

Cambios en los tests: la marca del nodo B en el planificador (antes la
llamada a `FUN_8c026b18`) pasa a ser una **marca por lectura** de su bandera
de niebla, que `start_render` lee justo después de los dos volcados.
`KOFXI_MMIO_MAX` sube a 1200 para poder comprobar las 1024 escrituras de la
paleta una por una.

Mutation testing: 59 mutaciones, 56 muertas más dos cubiertas con casos
nuevos (`gfx_store` sin retorno tras la SDRAM y el orden de lectura de las dos
mitades, ambos visibles con un origen en registros); la restante, la lectura
de 16 bits por MMIO, es equivalente con esta stub (devuelve 0 para 8/16 bits).
Revisión de equivalencia: PASS las dos.

## Levantamiento de `gfx_fog_params_pack` (2026-09-21)

`gfx_fog_params_pack` (`0x8C043A00`) es la llamada del prefijo de niebla de
`start_render` con `node+0x1CC` (el "FUN_8c043a00"). No toca hardware: lee un
bloque de parámetros y **serializa** hasta 24 palabras en el buffer
`0x8C149148` (datos desde `+8`, longitud en bytes en `+4`). La primera palabra
es `(params[4] & 0xFC300000) | ((params[0] & 0xF) << 22)`, y tres de sus bits
(22, 24 y 25, o sea los bits 0, 2 y 3 de `params[0]`) deciden qué campos
entran en tres bloques que se repiten (tras `+0x18`, tras `+0x34` y tras
`+0x50`): con el bit 25 entran cuatro campos por bloque (dos de ellos
opcionales por los bits 22 y 24), sin él sólo uno. **El significado de los
campos no está mapeado**: por la disposición (tres bloques paralelos con los
mismos bits) parecen tres canales o listas con las mismas opciones.

- Los bits 24-25 de `params[4]` **no** están en la máscara de la cabecera: las
  banderas salen sólo de `params[0]`. (Mi primer test lo suponía al revés y
  falló; el ASM tiene la razón.)
- Con `params` a cero (el estado por defecto en los tests) escribe 15 palabras
  y la longitud 60.

Con esto **`gfx_frame_node_start_render` depende sólo de `FUN_8c04108a`**
(más las nueve rutinas de `gfx_render_state_apply`).

Mutation testing: 47 mutaciones, 46 muertas; la restante es equivalente
(`|` frente a `+` en operandos que no se solapan). Revisión de equivalencia:
PASS.
