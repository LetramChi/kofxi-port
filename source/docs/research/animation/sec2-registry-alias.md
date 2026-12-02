# Sec2: alias del objeto seleccionado y descriptor +0xDC

Fecha: 2026-09-21. Continúa [el dispatch y objeto común](sec2-dispatch-object.md).

## Reproducción

```sh
python3 scripts/trace_sec2_object_registry.py decrypted/ax3201p01.fmem1.dec --json /tmp/sec2-object-registry.json
python3 scripts/sh4_disasm.py 8c0cab2e 48
python3 scripts/sh4_disasm.py 8c0cabc4 90
python3 scripts/sh4_disasm.py 8c07961e 30
python3 -m unittest discover -s scripts -p 'test_*sec2*.py' -q
```

SHA256 de imagen: `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657`.
El JSON guarda 9 ventanas crudas, pools y 73 candidatos de carga de las dos
bases. Estos candidatos no son 73 escritores ni prueban alcanzabilidad. El
modelo de direcciones es sintético; no sustituye una captura o emulación SH-4.
Este registro de objetos es distinto del registro de handlers de interrupción
implementado en `decomp/kofxi/src/registry.c`.

## 1. La entrada seleccionada copia un puntero de la tabla de slots

El bloque CAB2E–CAB5E calcula, con g en SP+68:

```c
s = byte(0x8C27CBA7 + 0x1F8*g);
record = dword(0x8C27CC0C + 0x1F8*g + 4*s);
dword(0x8C27CBF8 + 0x1F8*g) = record;
```

Lectura del byte en CAB4E, lectura del puntero en CAB5A, store en CAB5E.
Pools CABB0=8C27CBA7, CABB4=8C27CC0C, CABB8=8C27CBF8,
CABAE=01F8. El bucle exterior examinado usa g=0 y g=1.

Por tanto la diferencia de 0x14 entre las bases no implica objetos distintos:
la primera contiene aquí una **copia del puntero de un slot seleccionado**.
Ambos getters desreferencian después record+16; si consultan ese mismo slot,
devuelven el mismo objeto.

CAA80 crea el registro que se almacena en la tabla CC0C: el retorno r0 se
guarda en SP+88 y CAAA8 lo escribe en CC0C+stride*g+4*s. Una tabla vecina
CC00 se llena por otra creación (CAA44/CAA6C); no deben confundirse sus
payloads sólo porque comparten offsets de campos.

## 2. El descriptor codifica exactamente grupo y slot

En CABC4–CAC1C, g está en SP+56 y s en SP+52. Según un byte de configuración,
construye uno de estos valores en SP+36:

```c
descriptor = ((g << 2) & 0x0C) | ((s << 4) & 0x30) | (g & 3) | mode;
// mode = 0x100 o 0x200
```

Para el objeto de la tabla CC00, CAC6A escribe directamente el descriptor en
payload+0xDC. Para la tabla **CC0C** que interesa a E3A8:

1. CACBE–CACF8 obtiene record y payload=word32(record+16).
2. CAD02 pasa descriptor en r4; CAD00 pasa un word de personaje en r5;
   CACFC pasa payload en r6.
3. CAD06 llama **0x8C07961E** (pool CADC4).
4. 079632 escribe el descriptor en payload+0xDC, con literal 07967E=00DC.

El getter A377A extrae `(descriptor & 0x0C)>>2` y
`(descriptor & 0x30)>>4`. Los bits bajos duplicados y mode no afectan esa
selección. Ejemplo de aritmética: g=1, s=2 → descriptor 0x125/0x225 →
dirección de slot 0x8C27CE0C, en ambos modos.

## 3. Qué igualdad queda demostrada

Dados los stores anteriores y un slot representable por los dos bits:

```
entrada_seleccionada[g] == slots[g][s]
payload(slots[g][s]).DC codifica g,s
```

entonces el getter A3866 usado por los consumidores y A377A seguido de +16,
usado por el escritor de acción E3A8, seleccionan **el mismo payload** para
ese descriptor. Es una relación fundada en stores del binario, más fuerte que
coincidir en offsets EC/F0 o pertenecer al mismo subsistema.

El resultado es condicional al estado de la selección y del descriptor. No
significa que E3A8 modifique siempre al objeto actualmente seleccionado: puede
recibir un descriptor de otro slot. Tampoco prueba que la ruta de Sec2 se
haya ejecutado en una pelea concreta.

## 4. Otro escritor mantiene puntero e índice seleccionados

Se siguió también la ruta 0753C8–0753F2: carga CC0C+stride*g+4*s, donde s
procede del byte SP+90, y conserva record en SP+80 y payload en SP+72.
Más adelante:

- 075764 copia ese record a CBF8+stride*g;
- 075778 escribe el mismo byte SP+90 en CBA7+stride*g.

Pools 075410=8C27CC0C, 0757C8=8C27CBF8, 0757CC=8C27CBA7.
SP+90 se obtiene en 075334–075346 de otra tabla (base 8C27CBCC), indexada
por un byte local. Esto demuestra un mecanismo de actualización coherente de
la selección en esa ruta, sin atribuirle todavía cambio de personaje, líder u
otro evento. No es un inventario exhaustivo de escritores o de mutaciones
posibles entre las dos escrituras.

## Validación y límites

19 tests Sec2 pasan. Los nuevos controles verifican el cálculo de un descriptor
conocido, que mode no cambie la selección, y casos negativos: otro slot, otra
fila o cambiar la entrada seleccionada puede dar otro objeto. Memoria incompleta
no se interpreta como igualdad. El escáner comprueba alineación PC-relative
long y pools truncados.

Estos tests validan el modelo y el escáner, no la ejecución de los bloques
originales. El análisis estático no asigna todavía unidades físicas a +248/+24A
ni nombres cancel/hitstun al flag.

## Siguiente paso

Ya puede priorizarse el significado de los vecinos +248/+24A: seguir sus
lectores y los words salida+8/+10 de D114, ahora con una cadena de objeto
respaldada por el registro. Para validar la ruta en ejecución, capturar el slot
seleccionado, descriptor DC, EC, 24C y flags 238 en una misma actualización.
