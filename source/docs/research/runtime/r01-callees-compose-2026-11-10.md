# R01 — composición de los callees de 0C3B34/EC94 (10-nov-2026)

**Alcance:** componer en C los diez callees directos de `0C3B34` que ya
tenían cuerpo recuperado, registrarlos como overrides opt-in y medir un
diferencial combinado de `0C3B34` y los doce handlers EC94 frente a los
cuerpos emitidos con callees originales. **Resultado:** **PASS** con 77 casos,
209 guards, 393 llamadas exteriores comparadas, 54 152 entregas de poll/IRQ
comparadas y 16 MiB de RAM por caso. `092C28` y `086F54` quedan excluidos con
evidencia: no tienen cuerpo C y siguen originales en ambos lados.

## Cuerpos y adaptadores

Se añadió `decomp/kofxi/src/uni_a029_resource_callees_regs.c` con la
transcripción registro a registro de los cuatro callees que sólo tenían un
cuerpo semántico de RAM:

| Callee | Cuerpo nuevo | Frame | Accesos propios | Callees |
|---|---|---:|---|---|
| `0BF2B8` | `uni_a029_0bf2b8_regs` | 12 B | `read_fast`/`write` | 0 |
| `0825E4` | `uni_a029_0825e4_regs` | 8 B | `read` etiquetado/`write` | 0 |
| `0BCA62` | `uni_a029_0bca62_regs` | 4 B | `read` etiquetado/`write` | 0 |
| `0B1788` | `uni_a029_0b1788_regs` | 12 B | `read_fast`/`write` | `079A54` original |

Los adaptadores viven en `recomp/devices/uni_extra_abi.h` y conservan:

- **live context**: publican/importan el `Ctx` vivo en cada acceso y llamada;
- **FPU.SZ/FPSCR/FR/XF/FPUL**: el `Ctx` completo se compara y los cuerpos FPU
  mantienen el par `fr0/fr1` con `write32_plain` cuando `SZ=1`;
- **polls**: cada adaptador entrega el poll de entrada del cuerpo emitido antes
  de cruzar la ABI C;
- **IRQ**: `deliver_irq` se invoca sobre el `Ctx` vivo, y `poll` publica los
  ciclos acumulados antes de comprobar `next_event`;
- **llamadas**: `0B16D4` usa el contrato registro-exacto
  `call_effect_allocation`; `0939B0`, `0BF808` y `0B1788` reciben un callback
  de callee por `invoke_regs`; el resto de destinos anidados sigue original.

Se corrigieron dos adaptadores previos que no entregaban el poll de entrada:
`call_a029_0939b0` y `call_a029_0bf808`. También se sustituyó el alias de
`08D170` por una transcripción viva exacta (`call_a029_08d170`), porque las
etapas semánticas de `call_creation_counter` acceden a las tablas por HAL y
saltarían el observador de RAM/undo del diferencial.

### Overrides opt-in

`recomp/devices/uni_manual.cpp` registra, sólo por nombre explícito:

```text
uni_a029_0bf2b8_regs / 0x8c0bf2b8
uni_a029_0825e4_regs / 0x8c0825e4
uni_a029_0bca62_regs / 0x8c0bca62
uni_a029_0b1788_regs / 0x8c0b1788
uni_a029_0b16d4_regs / 0x8c0b16d4
uni_a029_08d170_regs / 0x8c08d170
```

`0C62D6`, `0939B0`, `0BF808` y `0A2060` ya tenían override propio. Ninguno se
selecciona en `default_boot`, `all` o `none`. Los contadores se publican como
`kofxi C a029_callees_compose: entries/returns`.

## Verificador

`recomp/tools/verify_uni_a029_callees_compose.cpp` compara, por caso:

1. **referencia**: cuerpo emitido de `0C3B34`/EC94 con los cuerpos emitidos de
   los diez callees y la interpretación original de sus destinos anidados;
2. **candidato**: cuerpo `_regs` y un `invoke` que compone los diez callees con
   los adaptadores C;
3. **Ctx completo** (r0–r15, `r_bank`, PC/PR/SR/SSR/SPC/T/MACH/MACL/FPUL/
   FPSCR/FR/XF/`cycles`), **RAM de 16 MiB**, **accesos ordenados** lectura/
   escritura, **ciclos**, **secuencia exterior de llamadas**, **conteo de
   accesos a dispositivo** y **traza completa de poll/IRQ** (`pc`, ciclos);
4. journal y undo sobre la RAM completa, y rechazo de cualquier fault.

La referencia de los callees se genera con
`scripts/export_uni_extra_e_reference.py` para las diez direcciones: así los
cuerpos compuestos se comparan contra código emitido, no contra una segunda
transcripción. Sus destinos anidados (incluidos `092C28` y `086F54`) corren por
`devinterp` en ambos lados.

### Cobertura

- `0C3B34`: 16 casos — selector 0 y 74, éxito de las dos allocaciones, fallo
  controlado de la segunda (libera la primera por `0B1788`), padre nulo,
  `FPSCR.SZ` 0/1 y variantes con IRQ vencido en la entrada.
- EC94: 5 casos por handler (6 en `4D9C`) — éxito con pool sintético, fallo de
  allocación, `FPSCR.SZ` 0/1, alineación 0/2 y una variante con IRQ vencido.

### Receta

```sh
docker run --rm -v "$PWD":/work -w /work/recomp kof02um-build:bookworm \
  bash -lc 'cmake -S . -B ../build/recomp-compose -DCMAKE_BUILD_TYPE=Release \
    -DDREAM_DEV_INTERPRETER=ON -DDREAM_WERROR=OFF'
cp build/recomp-docker/games/kofxi/gen/kofxi.cpp \
   build/recomp-compose/games/kofxi/gen/kofxi.cpp
docker run --rm -v "$PWD":/work -w /work kof02um-build:bookworm \
  bash -lc 'cmake --build build/recomp-compose \
    --target kofxi_verify_uni_a029_callees_compose kofxi_devices --parallel 8'
./build/recomp-compose/kofxi_verify_uni_a029_callees_compose \
  decrypted/ax3201p01.fmem1.dec \
  artifacts/r01-fixtures-2026-11-10/a24c8/uni-probe/return-8c0c6338-8c0a24c8-0.ram
```

Dos ejecuciones consecutivas producen la misma salida byte a byte
(SHA-256 `95adb769999f30082295ba19160673230384938e2087b7cfb23121a8d0e1586c`).

### Salida

```text
RESULT UNI_A029_CALLEES_COMPOSE ctx=1 ram=1 accesses=1 cycles=1 calls=1 polls=1 irq=1 cases=77 guards=209 call_events=393 irq_events=54152
CASE 0C3B34 cases=16
CASE 0C4ACE cases=5
CASE 0C4C32 cases=5
CASE 0C4D9C cases=6
CASE 0C4F9C cases=5
CASE 0C5238 cases=5
CASE 0C53E0 cases=5
CASE 0C5588 cases=5
CASE 0C56F4 cases=5
CASE 0C5854 cases=5
CASE 0C59E0 cases=5
CASE 0C5B42 cases=5
CASE 0C5C38 cases=5
COMPOSED composed_callees=10 excluded_original=2(092C28,086F54) call_reached=21/93/66/37/37/63/21/5/8/42
PASS UNI_A029_CALLEES_COMPOSE cases=77 guards=209 full_ram_bytes=16777216 ordered_accesses=ram_reads+stores entry_only=1 composed_callees=10 excluded_original=2
```

`call_reached` cuenta las llamadas exteriores a
`0BF2B8/0B16D4/0825E4/0BCA62/0939B0/08D170/0BF808/0B1788/0A2060/0C62D6`.
El conteo no incluye llamadas anidadas, que se comparan por estado completo.

## Decisión sobre 092C28 y 086F54

**Se excluyen de la composición C.** Evidencia:

- no existe prototipo ni cuerpo C para ninguno de los dos;
- sólo aparecen como hojas internas de `0939B0` (`092C28`) y de `0BF808`
  (`086F54`), o como llamada directa de `0C5B42` (`086F54`);
- el diferencial los ejecuta con el intérprete original en ambos lados y sus
  efectos quedan cubiertos por Ctx/RAM/accesos/ciclos/polls;
- recuperarlos exigiría una transcripción nueva sin contraparte C, fuera del
  alcance de esta composición.

No se inventó C ni se introdujo un stub. Los dos siguen siendo puentes
originales.

## Límites

- `entry-only`: no se reproduce el dispatch interno de resume del unit.
- Semillas sintéticas (pool, nodos y descriptores) sobre el snapshot R01; no es
  una ejecución natural ni una aceptación runtime.
- Los destinos anidados de `0A2060` (38), `0B16D4` (`079918`, `0B0CCC`,
  `0B1370`) y `0B1788` (`079A54`) siguen originales; sólo se compone la capa
  directa de `0C3B34`/EC94.
- `092C28`/`086F54` quedan originales por decisión explícita.
- No se retira ningún puente ni se valida contra Mac/Flycast/Dojo; el replay
  externo y la aceptación runtime siguen pendientes.
- El PASS es dirigido y reproducible; no cierra R01 ni la cadena de `0C3B34`.

## Evidencia

- Verificador: `recomp/tools/verify_uni_a029_callees_compose.cpp` SHA-256
  `29903821937f93e0592bf18924aaea7c523d205c1b66873bc35c3d3d2a2ba655`.
- Cuerpos: `decomp/kofxi/src/uni_a029_resource_callees_regs.c` SHA-256
  `7cc19578602e03ab6058cbb6392bed134de3f6c8ebaf86d4dfff53b021fe4d64`.
- Adaptadores: `recomp/devices/uni_extra_abi.h` SHA-256
  `2dd41d11eaf819a3801a4215ba62feb15939d89d81969e3ab785b6990c332076`.
- Registro opt-in: `recomp/devices/uni_manual.cpp` SHA-256
  `205f69d8053ecf990ce9191cccddf80dc37b95983b2edb0f23f39c9cdf487d86`.
- Build: `build/recomp-compose`, binario
  `kofxi_verify_uni_a029_callees_compose` SHA-256
  `0cd456dfcbb83b75859de5ef38a09011a742304d8373528e38b79e99e7f1e75d`.
- Referencias generadas: `uni_a029_compose_original.inc` SHA-256
  `286734b82f1b8137ef4c6fb4ab7878d85022aba89ba3a00c19b5ccaa82b5964d`;
  `uni_a029_compose_callees_original.inc` SHA-256
  `555a5c0abe64318155dd9ef85a60c0d4e76635ecd13adbad684a03653ff03ef0`.
- ROM `decrypted/ax3201p01.fmem1.dec` SHA-256
  `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657`.
- Snapshot `artifacts/r01-fixtures-2026-11-10/a24c8/uni-probe/return-8c0c6338-8c0a24c8-0.ram`
  SHA-256 `f9a9a843e6db72efba6fac0eeaf2a697c3ddbf141414c40b2346bc7d267e1f44`.
- JSON: [`r01-callees-compose-2026-11-10.json`](r01-callees-compose-2026-11-10.json).
