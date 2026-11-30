# R01 — auditoría del cierre transitivo de 0C6338 (10-nov-2026)

**Alcance:** enumerar lo que realmente alcanza el dispatcher `0x8C0C6338` y
separar «cuerpo C escrito» de «eslabón cerrado». **Resultado:** el grafo no es
`0C6338 → 0C3B34 → 0C6200`; el ciclo real vuelve por `0A2060`. El verificador
enumera 40 destinos y el volcado de las tablas
([informe](r01-dispatch-tables-2026-11-10.md)) añadió **12 handlers EC94** a su
lista de wrappers (como originales; las 10 filas que faltaban se añadieron al manifiesto el
10-nov, aunque llamadas/alcanzabilidad siguen calculadas sobre 3791).
De los 40 iniciales sólo 2 tienen C y ninguno está en `default_boot`. R01 no
se cierra con esta auditoría.

## Método

Auditoría estática sobre:

- `decomp/kofxi/src/uni_a029_0c6338_regs.c`;
- el `inc` emitido `build/recomp-docker/uni_a029_0c6338_original.inc`
  (regenerable con `--address 8c0c6338`);
- `decomp/kofxi/src/uni_resource_regs.c` y
  `uni_a029_0a2060_regs.c`;
- `docs/decomp/kofxi/function_manifest.json`,
  `call_site_inventory.tsv` y `function_manifest_summary.md`;
- `recomp/devices/uni_manual.cpp`, `uni_extra_abi.h`;
- los cuatro fixtures R01 (selectores y ramas observadas).

No es una ejecución: es un mapa de dependencias para elegir el siguiente lote.
Los estados `null` del manifiesto significan **desconocido**, no «sin C».

## Grafo mínimo y ciclo real

```text
0C6338 ──bsr 0x63FC──────────────────────────────► 0C6200  (C de registros, opt-in)
   │
   ├─jsr 0x6428 (bit 0x0100) ─► tabla 0x8C12CA70[low] ─► 38 destinos (guest)
   │
   ├─jsr 0x647E (low<96) ────► tabla 0x8C12CAE8[low] ─► 0C3B34 (opt-in C)
   │
   └─jsr 0x64B8 (low>=224) ──► tabla 0x8C12EC94[actor+0xEA] ─► [low-224] (guest)

0C3B34 ─► 0BF2B8, 0B16D4, 0825E4, 0BCA62, 0939B0, 08D170,
          0BF808, 0B1788, 0A2060, 0C62D6          (10 callees, 18 sitios)
   │
   └─0A2060 ─► 0A23FE / 0A242E / 0A24C8 ─► 0C6338   (ciclo de retorno)

0C0C1DB0 ──directo ×7──► 0C6338
0C0C70F0 ──directo─────► 0C6338
0C0C7258 ──directo─────► 0C6338
```

El par `0C3B34 → 0C6200` **no existe**. La cadena que hay que recorrer para
retirar puentes es la que vuelve por `0A2060`; `0C6200` es la rama directa
independiente.

## Destinos del dispatcher

El verificador enumera 40 destinos: 1 directo (`0C6200`) y 39 de tabla
(`recomp/tools/verify_uni_a029_0c6338_regs.cpp`, lista `CALLEE(...)`). El
manifiesto confirma que las 25 altas de la reconciliación del 5-nov están en
ese conjunto. El volcado EC94 del 10-nov resolvió 12 direcciones de código
adicionales; el verificador ya las lista y las 12 filas EC94 están en el
manifiesto desde el 10-nov. Las tablas derivadas de llamadas/alcanzabilidad siguen
calculadas sobre 3791 y la unión real de cuerpos sigue pendiente
([informe](r01-dispatch-tables-2026-11-10.md)).

| Grupo | Direcciones | C escrito | Override | Llamada compuesta |
|---|---|---:|---|---|
| Directo | `0C6200` | sí (`uni_a029_0c6200_regs.c`) | opt-in por nombre | C si se nombra |
| Handler | `0C3B34` | sí (`uni_resource_regs.c`) | opt-in por nombre | guest salvo override |
| Tabla CA70/CAE8/EC94 | 39 iniciales + 12 EC94 añadidos | 7 con C (grupo A); 5 pendientes B/C/D/E | ninguno | guest (`call_guest_indirect`) |

### Destinos EC94 añadidos al verificador

**Corrección 10-nov:** las 12 filas ya están en el manifiesto; la columna
«Manifiesto» conserva el estado previo. El grupo A (7) tiene C y 277 casos.

| Carácter | Índices | Dirección | Manifiesto | Generado |
|---|---:|---|---|---|
| 12 | 0 | `0x8C0C4ACE` | falta | 346 B |
| 12 | 1 | `0x8C0C4C32` | falta | 346 B |
| 14 | 0–1 | `0x8C0C4D9C` | falta | 500 B |
| 14 | 2–3 | `0x8C0C4F9C` | falta | 642 B |
| 14 | 4–5 | `0x8C0C5238` | falta | 398 B |
| 14 | 6–7 | `0x8C0C53E0` | falta | 398 B |
| 20 | 0–1 | `0x8C0C5588` | falta | 346 B |
| 21 | 0 | `0x8C0C56F4` | falta | 342 B |
| 24 | 0–2 | `0x8C0C5854` | 340 B (real 378) | 378 B |
| 28 | 0 | `0x8C0C59E0` | falta | 308 B |
| 28 | 1 | `0x8C0C5B42` | 210 B (real 238) | 238 B |
| 38 | 0 | `0x8C0C5C38` | falta | 354 B |

La tabla EC94 no es un vector plano de 32 entradas por personaje: solo las
primeras entradas de cada personaje son código. No se atribuyó un selector
concreto a cada índice.

Estados del manifiesto para los dos cuerpos con C:

| Dirección | `c_written` | `compared` | `integrated_runtime` | `accepted_scenario` | Estado real |
|---|---|---|---|---|---|
| `0C6338` | sí | sí | sí (opt-in) | sí (opt-in) | dispatcher de producción sigue original |
| `0C3B34` | sí | sí | sí (opt-in) | sí (opt-in) | handler compuesto sólo si se nombra |
| `0C6200` | sí | sí | sí (opt-in) | `null` | verificado 2.784+3; adapter opt-in |

El manifiesto **no codifica default-boot vs opt-in**; `integrated_runtime=true`
no debe leerse como «activo en el arranque». En `uni_manual.cpp` los tres son
opt-in (`0C6338`/`0C3B34` nunca en `default_boot` ni `all`).

## Callees de 0C3B34

Diez direcciones distintas en 18 sitios (`uni_resource_regs.c:97-282`):

| Dirección | C | Estado | Override |
|---|---|---|---|
| `0x8C0BF2B8` | sí | comparado | ninguno |
| `0x8C0B16D4` | sí | C escrito | ninguno |
| `0x8C0825E4` | sí (`uni_request_animation`) | comparado | ninguno |
| `0x8C0BCA62` | sí | comparado | ninguno |
| `0x8C0939B0` | sí (`uni_a029_0939b0_regs`) | comparado + 6/6 runtime | opt-in por nombre |
| `0x8C08D170` | sí | C escrito | sólo `KOFXI_C_CREATION_CHAIN` |
| `0x8C0BF808` | sí (`uni_a029_0bf808_regs`) | comparado sintético | opt-in por nombre |
| `0x8C0B1788` | sí (`uni_interp_forward_object`) | comparado | ninguno |
| `0x8C0A2060` | sí | integrado opt-in (directo) | override directo; composición `08258C` separada |
| `0x8C0C62D6` | sí (`uni_a029_0c62d6_regs`) | comparado + natural-like | opt-in por nombre; 0 ejecuciones en el escenario |

Con el combo opt-in `0C6338+0C3B34`, los diez siguen siendo guest.

## Puentes que quedan

1. `calls->invoke → call_guest_indirect` en las 4 salidas del dispatcher; sólo
   `0C3B34` puede interceptarse.
2. 18 `INVOKE` dentro de `0C3B34` hacia sus 10 callees.
3. `0C6200`, `0C62D6`, `0939B0` y `BF808` tienen override opt-in; `0939B0`
   ejecutó 6/6 y los tres callees dieron 670 muestras EQUAL en el escenario.
4. Los cinco puentes semánticos de A029 siguen abiertos; `0A2060` ya tiene
   override directo opt-in, pero la composición `08258C` sigue separada.
5. `0C6338` y `0C3B34` no están en `default_boot` ni en `all`.

## Prioridad para el cierre

| # | Trabajo | Por qué | Evidencia necesaria |
|---|---|---|---|
| 1 | `0C6200` — hecho | C de registros verificado 2.784+3 y adapter opt-in | falta aceptación en partida/replay |
| 2 | `0C62D6` — hecho opt-in | 96 casos sintéticos + override; 0 ejecuciones en el escenario | falta ejecución natural en partida/replay |
| 3 | `0C0939B0` + `0BF808` — hechos opt-in | 32+6 casos; 0939B0 6/6 y 670 EQUAL; BF808 0 ejecuciones | falta ejecución natural de BF808 |
| 4 | `0A2060` — hecho | override directo opt-in, 189/189 entradas y 670 muestras EQUAL | faltan IRQ, replay completo y aceptación |
| 5 | Recuperar los 12 handlers EC94 | grupo A (7) con C+override y 277 casos; quedan `5238/53E0/4F9C/59E0/4D9C` | cuerpo C y un caso por índice |
| 6 | Regenerar llamadas/alcanzabilidad | las filas EC94 ya están, pero los TSV siguen en 3791 | recalcular con la convención documentada |

Después: extender `verify_uni_a029_0c6338_regs` a todos los selectores/actores
observados, repetir el caso IRQ en los callees y sólo entonces evaluar retirar
puentes. Un PASS dirigido no retira un puente (plan §5).

## Límites

- Auditoría estática; no demuestra que una rama no se ejecute ni que un cuerpo
  desconocido sea alcanzable.
- El mapa índice→destino de las tablas vive en ROM/RAM; el volcado del 10-nov
  resuelve 12 destinos EC94 adicionales, pero no atribuye un selector concreto
  a cada índice ni demuestra que esta sesión los haya alcanzado.
- El volcado EC94 es estático: una tabla poblada no prueba alcanzabilidad.
- El manifiesto mezcla estados históricos (`integrated_runtime`) con la
  realidad opt-in; hace falta un campo de selección por defecto.
- `0C3B34` tiene un límite de cuerpo que excluye un posible epílogo compartido
  de 10 bytes; no se recalcula aquí.
- `0C0C1DB0` reentra al dispatcher en 7 sitios; no se auditó su cierre.

## Impacto en el plan

El paso 4 de «Retomar R01» decía `0C6338 → 0C3B34 → 0C6200`. Debe corregirse:
`0C6200` es una rama directa, y el ciclo que hay que cerrar es
`0C6338 → 0C3B34 → 0A2060 → 0A23FE/0A242E/0A24C8 → 0C6338`, más las
reentradas directas `0C0C1DB0/0C0C70F0/0C0C7258`.

## Evidencia

- `docs/research/runtime/r01-0c6338-irq-2026-11-10.md` (IRQ natural).
- `docs/research/runtime/r01-dispatch-tables-2026-11-10.md` (volcado EC94).
- `docs/research/runtime/r01-0c6338-natural-2026-11-10.json` (3/3 sin IRQ).
- `docs/reports/reconciliacion-inventario-0c6338-2026-11-05.md` (conjunto de 40 del verificador).
- `docs/decomp/kofxi/call_site_inventory.tsv:10346-10350,10407,10414,13944-13950`.
- `docs/decomp/kofxi/function_manifest.json` (estados por dirección).
