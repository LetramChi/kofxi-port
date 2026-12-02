# Registro C de la pareja de contacto de Ash 88

> Corrección del 10 de octubre: la interpretación del byte BIOS `0x8405`
> descrita abajo quedó descartada. La rutina original lee orientación en
> `objeto + 0x8C`, con atacante obtenido desde `0x8C35A9A8`. El diferencial
> actualizado cubre ocho variantes sin espejo BIOS. Véase
> [la ampliación F4](f4-contact-facing-correction-2026-10-10.md).

La función original `0x8C0B4C86` (`uni_record_contact_pair`) quedó levantada en
C y disponible mediante `KOFXI_C_FUNCS=uni_record_contact_pair`. Registra los
datos de las dos cajas en las colas de luchador, actualiza sus flags de facing
y marca el word de contacto del actor. El código conserva lecturas separadas
de los globals y lecturas/escrituras de los bytes de caja y cola.

## Diferencial aislado

`kofxi_verify_uni_contact_pair` ejecuta la función original con el intérprete
SH-4 y la implementación C desde la captura previa al primer store de la
entrada `0x8C0B4C86`:

```sh
build/recomp/kofxi_verify_uni_contact_pair \
  artifacts/uni-decomp/ash-versus/f3-contact-entry-capture-2026-10-09/uni-probe/entry-8c0b4c86.ram
```

Resultado: dos variantes pasan con retorno y los 16 MiB de RAM idénticos,
excluyendo los 24 bytes de la pila ABI privada que la implementación C aloja
en la pila del host. Se conservó el byte de BIOS `0x8405` fuera de la captura
de RAM: el verificador lo inicializa al valor que toma la rama activa observada
en juego, y prueba ambas condiciones de disponibilidad de la segunda cola.
Por eso el diferencial aislado verifica estados capturados y la rama de cola,
pero no cubre ambos valores del byte de BIOS desde una captura completa de BIOS.

## Partida integrada

El escenario `ash-close-hit.toml` se corrió 120 frames de pelea con el mismo
binario, UNI, flash inicial, semilla e input, primero sin overrides y luego
con `KOFXI_C_FUNCS=uni_record_contact_pair`. Los dos runs finalizaron con
código 0. El log de la segunda ejecución confirma entrada a `0x8C0B4C86`.
El comparador está en
[`ash-88-pair-manual-c-2026-10-09.json`](ash-88-pair-manual-c-2026-10-09.json):

- 119 muestras, sin primera diferencia en estado por frame.
- Sin primera diferencia en los eventos comparados.
- Bloques de 0x600 bytes de ambos luchadores iguales.
- Mismos stores visibles: vida 112→109, stun 112→106 y recuperación 106→107.
- Diferencia de ejecución reportada aparte: −2 ciclos guest desde el primer
  frame posterior al call C.

El comparador excluye `collision_queue_args` de la lista de eventos porque esa
observación depende del store en el PC original `0x8C0B4D10`, que no se ejecuta
cuando el cuerpo C sustituye a la función. La cola resultante queda cubierta
por la igualdad byte a byte de ambos bloques de luchador; no se afirma igualdad
del resto de la RAM ni de los ciclos guest.

Esta función es un eslabón de la cadena y no completa F3: faltan otras
condiciones de contacto, ampliar la selección de acción/entrada, y activar y
comparar en C la cadena piloto completa.

## Selector cercano/lejos y cola de contacto juntos

La prueba siguiente activa simultáneamente
`uni_normal_attack_is_far` (`0x8C07FF10`) y `uni_record_contact_pair`
(`0x8C0B4C86`) contra la misma base del mismo binario:

```sh
KOFXI_C_FUNCS=uni_normal_attack_is_far,uni_record_contact_pair \
  python3 scripts/run_recomp_versus.py \
    --scenario recomp/scenarios/ash-close-hit.toml --frames 120 --headless \
    --uni-probe rom_samples/personajes/0004_0000.UNI \
    --uni-first 0 --uni-last 119 \
    --out artifacts/uni-decomp/ash-versus/f3-chain-candidate-2026-10-09
```

Los dos logs confirman que se entró a ambas funciones. La comparación pasa con
119 muestras, eventos observables y bloques de los dos luchadores iguales; los
contadores de hit/stun coinciden. Los 14.561 eventos de instrucciones del
predicado de distancia desaparecen como se espera cuando esa función también
se ejecuta en C. El primer cambio de PC se informa aparte y no viene acompañado
de una diferencia de estado. Esta ejecución cubre dos nodos recuperados juntos,
no todas las restricciones de selección ni toda la cadena de fórmulas y
aplicación del combate.
