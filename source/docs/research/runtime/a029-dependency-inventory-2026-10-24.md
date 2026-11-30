# R01 — Revalidación de las dependencias de A029

Base: `395c271`. Inspección de `uni_script_a029`, manifiesto y cuerpos emitidos
del build Windows existente. **Inventario estático de fuentes emitidas**, no
equivalencia independiente de SH-4 ni aceptación de partida. No se han retirado
puentes ni cambiado estados de recuperación con este inventario.

## Resultado

Las ocho direcciones siguen presentes como `uni_sec4_original_call` en A029.
El manifiesto conserva `c_written=null` en las ocho: significa **sin determinar**,
no demuestra ausencia universal de una implementación equivalente. La búsqueda
en `decomp/kofxi/src/uni.c` confirma los ocho puentes, sin cuerpo por esas
direcciones identificado en este corte.

| Dirección | Bytes medidos en manifiesto | Instrucciones comentadas por el emisor | Destinos directos emitidos adicionales |
|---|---:|---:|---|
| `0x8C082616` | 60 | 30 | `0x8C0BC7B8`, `0x8C082664`, `0x8C0829AC` |
| `0x8C0844FC` | 170 | 85 | `0x8C084142` |
| `0x8C0824B8` | 92 | 46 | `0x8C0C6338` |
| `0x8C08258C` | 74 | 37 | `0x8C0A2060` |
| `0x8C076808` | 74 | 37 | `0x8C0A5BF0`, `0x8C087CAA`, `0x8C0B1A16`, `0x8C0B1A64`, `0x8C0B1AB4`, `0x8C0B1B94` |
| `0x8C0B1804` | 126 | 63 | `0x8C0A3806` |
| `0x8C078F80` | 346 | 173 | `0x8C0CF610`, `0x8C079130`; además un sitio `call_indirect` |
| `0x8C079230` | 92 | 46 | Ninguno |

Los bytes no equivalen a dos veces el número de comentarios: las mediciones
de cuerpo y los spans emitidos tienen métodos distintos; no recomputar tamaños
desde el listado. El `call_indirect` del emisor puede representar una salida de
tabla de saltos; no se cuenta automáticamente como un callee externo nuevo.

Los drenajes `0824B8/08258C` ya estaban identificados como consumidores de colas
de extras `0x4000/0x8000`, con stride de 12/8 bytes. Reutilizar ese estudio, no
reinferir que son writers directos de hitboxes:
[consumidores previos](plan-estudio-extras-section10.md).

## Primer sublote elegido: `0x8C079230`

Es una dependencia obligatoria del camino final de A029 y no añade callees.
Permite cerrar un extremo real de la cadena antes de ampliar coordinadores.
Mantener nombre por dirección hasta aclarar la semántica de sus campos.

Comportamiento observado en el cuerpo emitido:

1. Guarda r4 en un marco de pila de 16 bytes.
2. Si falta el bit `0x08` del byte `object+0x281`, retorna sin tocar el objeto.
3. Si falta el bit `0x20` de la word `object+0x270`, también retorna.
4. Si `object+0x200` no es cero, **relee**, incrementa y guarda el puntero;
   después relee el puntero y copia su byte a `object+0x204`.
5. Con puntero cero, limpia el byte `object+0x204`.
6. En ambas ramas activas, relee y activa `0x80` en `object+0x498`.

Es un contrato de campos, no prueba de que el stream represente una mecánica
concreta. Conservar relecturas, anchos, wrap y orden. Las lecturas del emitido
son rápidas; los stores son etiquetados por PC. No sustituir unas por otras
si se compara el estado observado por callbacks.

### Pruebas que debe traer la recuperación

- Gates byte/word y ramas de puntero cero/no cero; bytes con signo, alias de
  puntero/destino y límites de incremento.
- Registros y pila, T/PR, ciclos de cada rama y estado FPU no modificado.
- RAM rápida activada/desactivada, observaciones y mutaciones durante accesos;
  distinguir el contrato semántico del contrato vivo completo.
- IRQ en la entrada y retornos no locales, antes de registrar un override.
- Diferencial aislado contra instrucciones y/o cuerpo emitido, con identidad
  y controles negativos; luego composición con A029 y replay con entradas C.

El verificador de resolvers contiene modos `KOFXI_VERIFY_SEC4_A029_ONLY` y
captura de entrada con `KOFXI_DIAG_CAPTURE_A029_ENTRY`. Requieren RAM completa
y fixture coherente; excluyen la pila privada `0xD000..0xF000` en su comparación
capturada. No presentarlos como comparación universal de CPU/RAM global.
Las capturas históricas `artifacts/uni-decomp` no están en este checkout;
preparar/reconstruir evidencia reproducible antes de aceptar integración.

## Reproducción del inventario

```text
python scripts/kofxi/inventory_a029_dependencies.py --generated-source build/recomp-win-window/games/kofxi/gen/kofxi.cpp --out docs/research/runtime/a029-dependency-inventory-2026-10-24.json
python -m unittest discover -s tests -p test_a029_dependency_inventory.py
```

En otro build, seleccionar explícitamente su fuente generada. El
[JSON](a029-dependency-inventory-2026-10-24.json) conserva hashes de fuente,
manifiesto y cuerpos, tamaños y formas de acceso. Los hashes de cuerpos
normalizan a UTF-8/LF al extraer; el hash de fuente identifica los bytes crudos.
Tres tests pasan: extracción sin confundir declaraciones, inventario de calls
y estado desconocido, rechazo de fuente ausente o truncada.

## Estado al cerrar este estudio

Inventario revalidado y primer sublote elegido. R01 sigue **en curso**: ocho
puentes, recuperación/contratos de `079230` pendientes y ninguna aceptación
runtime nueva. No cambia el conteo de C ni el de funciones comparadas.
