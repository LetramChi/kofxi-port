# Sec2: los campos vecinos alimentan un estado de entradas

Fecha: 2026-09-21. Continúa [el alias del objeto seleccionado](sec2-registry-alias.md).

## Reproducción

```sh
python3 scripts/trace_sec2_neighbor_fields.py decrypted/ax3201p01.fmem1.dec fs_extracted --json /tmp/sec2-neighbors.json
python3 scripts/sh4_disasm.py 8c0e483c 150
python3 scripts/sh4_disasm.py 8c08111c 220
python3 scripts/sh4_disasm.py 8c07bd90 62
python3 -m unittest discover -s scripts -p 'test_*sec2*.py' -q
```

JSON con hashes de imagen/UNI, offsets de registros, rutas y ventanas de bytes.
22 tests Sec2 pasan. Las nuevas pruebas controlan campos independientes del
registro, máscara, fronteras de la tabla y rechazo de truncados.

## Origen: Sec1, no Sec2

En D114, para un registro válido de 22 bytes de Sec1 subtabla 4:

| Salida D114 | Origen exacto | Instrucciones | Destino del wrapper |
|---|---|---|---|
| word +8 | word del registro +10, AND 0x3F00 | D2A8–D2B4; pool D2EA=3F00 | selector 0 → obj+248 |
| word +10 | byte alto del word del registro +4 | D194–D1A2 | selector 1 → obj+24A |

Se calculan antes de la rama de tipo 0/1/2/3 que decide el word salida+0.
No son otros parámetros de Sec2: son **campos de Sec1** procesados por la
misma función. Sec2 proporciona en la ruta estudiada el valor comparado con
la acción actual que habilita la carga de estos vecinos.

## Consumidor: máscara y selector hacia un estado de entradas

E483C recibe el objeto. Si ambos words 248/24A son cero, retorna. Si alguno
es distinto de cero:

1. E4870 llama A3E2 con descriptor DC. Devuelve `(DC & 3) + (DC & 0x200 ? 4 : 0)`.
2. E488A llama **0x8C08104C** con r4=ese índice, r5=u16(obj+24A),
   r6=word(obj+248), r7=1.
3. 8104C conserva `r6 & 0x3F00`. Si selector<35 llama 8111C directamente.
   Para selector>=35 consulta un recurso adicional antes de llamar 8111C
   con selector cero; esa rama no se interpreta por completo en este lote.
4. 8111C traduce el selector a un patrón bajo y lo combina mediante OR con
   la máscara 0x3F00. En 811DA llama **0x8C07BC1C**, r4=índice,
   r5=máscara combinada, r6=1 en esta cadena.

El patrón bajo procede de 32 words en 0x8C110F80:

- selectores 0/1 → 0;
- 2..17 → tabla[selector−2];
- 18 → 1;
- 19..34 → tabla[selector−3].

Los words de la tabla son combinaciones de bits bajos entre 1 y 10. Todavía
no se asignan nombres arriba/abajo/izquierda/derecha a esos bits ni letras de
botones a los bits altos.

BC1C opera sobre base **0x8C21408C + 0x22E*índice**. Los bits 0100, 0200,
0400, 0800, 1000 y 2000 controlan seis words en offsets +14,+16,+18,+20,+22,+24,
escritos con r6 o cero. Además combina historial y actualiza:

```c
previous = old_word(base + 4);
word(base + 2) = previous;
word(base + 4) = current; // resultado del procesamiento previo de máscara/historial
word(base + 6) = (previous ^ current) & current;
word(base + 8) = (previous ^ current) & previous;
```

BC1C también aplica reglas y mantiene historial antes de ese bloque: `current`
no debe sustituirse sin más por la máscara recibida. Las fórmulas en BD90–BDCC
son las de flancos de activación y liberación. Esto respalda interpretar la
cadena como **generación/actualización de estado de entradas**, no como una
integración directa de velocidad, daño o hitstun. El papel exacto (p. ej. control
CPU u otro modo) requiere enlazar los lectores de ese estado y sus callers.

El caller común E24E4 llama E483C en E2862, mediante pool E2884, después
del procesamiento del flujo de bytes investigado. Por tanto no es un lector
ajeno encontrado únicamente por coincidencia numérica de offsets.

## Cruce con el corpus de rutas Sec2

Se extrajeron los campos de los mismos 173 registros filtrados (40 archivos).
No son capturas de ejecución ni 173 valores independientes.

| Máscara salida+8 / obj+248 | Rutas |
|---|---:|
| 0400 | 84 |
| 0800 | 82 |
| 0C00 | 2 |
| 0100 | 1 |
| 0200 | 1 |
| 0500 | 1 |
| 0A00 | 2 |

| Selector salida+10 / obj+24A | Rutas | Patrón bajo de 8111C |
|---|---:|---:|
| 4 | 68 | 8 |
| 8 | 68 | 4 |
| 0 | 35 | 0 |
| 19 | 2 | 2 |

Todos los selectores de esta muestra usan la rama directa (<35). Todas las
máscaras son no nulas y quedan dentro de 0x3F00. Esto encaja con la ruta del
consumidor; no demuestra que cada registro supere el gate de acción y la
bandera alta del byte que habilita su carga.

## Límites y siguiente paso

Los nombres de trabajo apropiados son `máscara de entrada candidata` para
248 y `selector de patrón/secuencia` para 24A. Sec2 conserva el papel de
valor esperado en una condición sobre actionID; no se renombra como input.
Los otros stores examinados en E248C/E2494, E2640/E2648, E2688/E2690,
E2ABA/E2AC2, E7DC0/E7DC8, E819E/E81A6 y E8A02/E8A0A limpian estos words.
El escáner también encuentra coincidencias de pila y otros objetos: no se
presenta como inventario exhaustivo de lectores.

Siguiente prueba: seguir los lectores de 0x8C21408C y establecer si esta ruta
produce entradas para CPU, reproducción u otro controlador. Una captura
simultánea del descriptor, 248/24A, máscara resultante y estado actual/previo
permitiría asignar botones/direcciones sin extrapolar de otras plataformas.
