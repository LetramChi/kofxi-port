# Callers alternativos del contexto UNI: análisis estático

Fecha: 2026-09-23

Este informe sigue los cuatro call-sites que aparecieron como `PR` en la
captura del clasificador/resolvedor de contexto. Los literales se leyeron de
`decrypted/ax3201p01.fmem1.dec` con base de importación `0x8C00FF00`.

## Resumen

| Función | Entrada observada | Gate/campos | Llamada UNI |
|---|---|---|---|
| `0x8C0789EC` | resolvedor | `object+0x48C` contra `0x1FE0`, `0x1` y `0x04000000` | `(object, 0, 0)` a `0x8C0B6440` |
| `0x8C078BEA` | resolvedor | `object+0x48C & 0x00380000`; `object+0x4FE != 0` | `(object, 1, 0)` a `0x8C0B6440` |
| `0x8C07DA5A` | clasificador | `object+0xEA`, `object+0xF7`, argumento `r6`; después flags `object+0x49C` | `(selector, state_byte, r6)` a `0x8C0B6388` |
| `0x8C06E348` | clasificador | `object+0xEC`, `object+0xF7`, `object+0xEA`; actualiza `object+0x490` | `(selector, state_byte, actionID)` a `0x8C0B6388` |

## `0x8C0789EC`

La función recibe el objeto en `r4` y devuelve `-1` si alguno de los gates
falla:

```text
if (object->u32_at_0x48C & 0x00001FE0) return -1;
if (object->u32_at_0x48C & 0x00000001) return -1;
if (object->u32_at_0x48C & 0x04000000) return -1;
return context_resolve(object, 0, 0) ? 0 : -1;
```

El call-site `0x8C078A3C` produjo ocho entradas runtime en el slot 4. El
resolvedor recibe `r5=0`, confirmando el primer modo observado, pero esto no
prueba que el origen sea Sec1: el objeto y sus flags son la fuente inmediata.

## `0x8C078BEA`

Esta variante usa una segunda combinación de estado:

```text
if (object->u32_at_0x48C & 0x00380000) return -1;
if (object->u16_at_0x4FE == 0) return -1;
return context_resolve(object, 1, 0) ? 1 : -1;
```

El call-site `0x8C078C30` apareció una vez y confirmó `r5=1`. El tercer
argumento permanece en cero en esa observación.

## `0x8C07DA5A`

La función conserva los argumentos originales en la pila, prepara el objeto
para el clasificador y pasa:

```text
selector = u16(object + 0xEA);
state_byte = u8(object + 0xF7);
class = context_classify(selector, state_byte, original_r6) & 0xF0;
```

El resultado se compara con `0x00, 0x10, ..., 0x60`. Para las clases
observadas, la función consulta `object+0x49C` con una máscara dependiente de
la clase y devuelve un booleano/resultado de gate. El runtime produjo calls
desde `0x8C07DA86` con selector Gato `0x0D`, pero no pasó por el dispatcher
Sec1 identificado en `0x8C0B9234`.

## `0x8C06E348`

En la parte que contiene el call-site `0x8C06E6D4`, los argumentos son:

```text
action_id = u16(object + 0xEC);
state_byte = u8(object + 0xF7);
selector = u16(object + 0xEA);
class = context_classify(selector, state_byte, action_id) & 0xF0;
```

El resultado se conserva en un byte local. Las ramas para clases `0x00` y
`0x10` limpian el bit `0x02` de `object+0x490`; las clases `0x20..0x50`
observadas lo ponen. Esta función también consulta lectores de parámetros y
Sec17 antes de este gate, por lo que la clasificación pertenece a una ruta de
status/efecto del objeto y no demuestra por sí misma ejecución del intérprete
Sec1.

## Conclusión

Los cuatro callers explican los hits runtime que antes parecían provenir del
builder Sec1. Son consumidores alternativos de la misma clasificación y
resolución de contexto, alimentados por campos del objeto (`+0xEA`, `+0xEC`,
`+0xF7`, `+0x48C`, `+0x490`, `+0x49C`, `+0x4FE`). La cadena estática
`runtime_update_dispatch → sec1_event_builder → interpreter` permanece válida
como código recuperado, pero no queda demostrada como la fuente de estas
capturas. Ningún campo recibe todavía un nombre de gameplay.
