# Transcripción mecánica de cuerpos C

`scripts/uni_transcode.py` convierte una unidad SH-4 ya generada (`build/recomp/games/kofxi/gen/`)
en un cuerpo C portable para `decomp/kofxi/src/uni.c`. Existe para cubrir volumen: el plan F4-F9
necesita cientos de cuerpos y escribirlos a mano no escala. La puerta de calidad no cambia: un cuerpo
sólo se acepta si pasa el diferencial real (`recomp/tools/verify_uni_scene_transition.cpp`,
modo `--state-driver`) sobre entradas capturadas de la sonda.

## Uso

```sh
python3 scripts/uni_transcode.py 0x8C06E3A8 --out artifacts/analysis/uni_8c06e3a8.c
```

El cuerpo se añade a `uni.c` con su prototipo en `uni.h` y una rama en `driver_body` del verificador:

```c
if(pc==0x8C06E3A8u)return uni_8c06e3a8(frame+16u,r4,r5,r6,r7,calls);
```

`frame` es `sp_nativo - 16` en ese modo, así que `frame+16` es la pila del invitado a la entrada.

## Contrato

- Registros del invitado en un array local; `r[15]` arranca en `sp`.
- Memoria del invitado por `hal_mem_read8/16/32` y `hal_mem_write8/16/32` (mismo orden y anchura que
  el original, que es lo que compara el diferencial).
- Llamadas por `calls->invoke_many` con los cuatro registros de argumento y, como quinto, la palabra
  en `r[15]` (lo que el callee original leería en su pila de entrada). Las indirectas usan el mismo
  puente con el destino ya resuelto por el generador o con el registro calculado.
- El cuerpo **no** modela ciclos ni entrega de IRQ: eso es del adaptador de runtime, y así se declara
  en la fila del tracker.

## Límites (rechazo explícito, nunca silencioso)

Escribe `sr`; usa registros bancarios; usa FPU (`fr`, `fpscr`); usa `vbr/ssr/spc/sgr/dbr/fpul`; usa
formas de acceso que el transcodificador no modela. En esos casos hay que escribir el cuerpo a mano.

## Estado

Validado con `0x8C06E3A8` (el update de estado del lote de movimiento): 421 instrucciones, 12 llamadas,
PASS en dos entradas reales. Antes ya se había cazado con el diferencial un bug del propio
transcodificador (ramas que compartían línea con su carga de ciclos) y una carencia del harness
(`invoke_many` sin definir en el modo `--state-driver`).

## Contrato revisado: el cuerpo trabaja sobre el fichero de registros

La primera versión pasaba `sp`, `pr` y cuatro argumentos y despachaba las llamadas con
`invoke_many(r4..r7, palabra de pila)`. Falso para este código: `0x8C0B6388` llama a
`0x8C0FC658` con **destino en r1, origen en r2 (0x8C111630) y recuento en r0** — el callee
recibía ceros, no inicializaba la tabla local y el cuerpo devolvía 0x53 donde el original
devuelve 0, con accesos externos y RAM idénticos (la copia ocurre en el marco privado).

Contrato actual, que es el que el runtime ya usa para el tramo de solicitudes:

```c
uint32_t uni_<addr>(UniSec4Regs *regs, const UniSec4Calls *calls);
```

El cuerpo lee y escribe el fichero de registros del llamante y entrega **ese mismo puntero**
al puente (`calls->invoke_regs`), así que la llamada al invitado corre sobre los registros y la
pila del llamante, exactamente como una llamada en línea: los argumentos en r0..r3, los cuatro
habituales en r4..r7 y el quinto en r[15] funcionan sin casos especiales. El harness lo
implementa marshalling a un `Ctx` y devolviendo el fichero completo tras el retorno; el
adaptador de runtime hará lo mismo con el `Ctx` vivo y `call_guest_indirect`.

## Otros dos bugs que cazó el diferencial

- `shad`/`shld` no son desplazamientos a la derecha: con cuenta no negativa desplazan a la
  **izquierda** (y a la derecha con cuenta negativa por 32-(cuenta&31)). Los cuerpos llaman a
  `uni_shad`/`uni_shld`, copiados de `third_party/dream-recomp/runtime/include/dream/runtime/shared/ops.h`.
- Una rama puede compartir línea con su poll de IRQ
  (`if (!t) { if (c.cycles >= c.next_event) { deliver_irq(c, m); } goto L_x; }`): descartar la
  línea entera pierde el salto. Ahora se recorta sólo el poll, por llaves.

## Cuerpos validados con este contrato

`0x8C06E3A8` (421 instrucciones, 12 llamadas), `0x8C076870` (189), `0x8C0B6388` (88) y
`0x8C0DC6B4` (447): los cuatro pasan `--state-driver` en dos entradas reales cada uno, con
`ctest` 8/8.

## Varios retornos por cuerpo

Los cuerpos pueden contener más de un `rts` (el generador emite un epílogo por retorno, y los
bloques posteriores siguen siendo destinos de salto). El transcode emite un `return regs->r[0];`
en cada uno y **salta su bloque de epílogo** en lugar de cortar el cuerpo; cortar dejaba
etiquetas usadas y sin definir (`L_8c07744e`, `L_8c0a4ab6`), que el compilador detectó. También
recorta la llave final de la función generada, que no pertenece al cuerpo.

## Cobertura del lote de movimiento

`scripts/uni_coverage.py` recorre el cierre transitivo de llamadas directas desde unos puntos de
entrada y cruza los cuerpos de `uni.c` con las filas del tracker. Para el lote de movimiento
(semillas `0x8C075A2C`, `0x8C06E3A8`, `0x8C0A4410`, `0x8C075952`, `0x8C076870`, `0x8C0DC6B4`, tres
niveles) quedaban doce cuerpos; diez ya están transcritos y verificados
(`0x8C076EAC`, `0x8C076EDE`, `0x8C0773F8`, `0x8C07CBD8`, `0x8C09EB60`, `0x8C0A4A78`, `0x8C0CF610`,
`0x8C0A37B8`, `0x8C0BCA26`, `0x8C0A3644`) sobre el escenario `f4-movement-ash-oswald`, y dos
(`0x8C0DCAA8`, `0x8C0DCB04`) quedan escritos sin verificar porque el escenario no los ejecuta.
