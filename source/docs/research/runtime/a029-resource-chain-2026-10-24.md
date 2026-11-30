# R01 — Drenajes de recursos y hoja `0x8C0C6200`

Base: `b758f91`. Se inspeccionan los dos drenajes pendientes de A029 y se
recupera la hoja terminal del drenaje `0x4000`. **A029 conserva seis bridges**:
no se sustituye un bridge a un wrapper por otro a su consumidor y se cuenta eso
como retirada completa de la dependencia.

## Cadena y ABI observado

El estudio previo de [extras Section10](plan-estudio-extras-section10.md)
ya identificaba tablas, strides y consumidores. La nueva inspección de fuentes
emitidas confirma, sin afirmar un grafo binario exhaustivo:

| Función | Bytes del manifiesto | Destinos directos emitidos |
|---|---:|---|
| `0824B8` | 92 | `0C6338` |
| `08258C` | 74 | `0A2060` |
| `0C6338` | 410 | `0C6200` |
| `0A2060` | 4884 | 38 destinos distintos |

El [inventario con dependencias](a029-resource-chain-inventory-2026-10-24.json)
conserva tamaños, hashes de cuerpos, destinos y formas de acceso. Es análisis
de fuentes emitidas; no prueba que todos los destinos se ejecuten ni excluye
calls indirectas del binario. No se infieren callers por grep.

`0824B8` relee su contador byte en `0x8C217924` en cada iteración y finalmente
lo limpia; tabla `0x8C217928`, stride 12. Antes de llamar a `0C6338` apila, en
este orden: word `entry+10` con signo extendido, word `entry+8` con signo
extendido, long `entry+0`; pone long `entry+4` en r4. Al entrar al consumidor,
esos tres argumentos están en `SP+0/+4/+8`. **No son r5/r6/r7**.

`0C6338` interpreta argumentos en pila con reglas de alineación y bits de
selector; su rama `0x1000` llama a `0C6200` con **r4–r7**. El bridge actual
`UniSec4Calls.invoke` solo transporta r4–r6 y el verificador rechaza count>3.
No añadir un stub, recortar esa rama ni pasar tres registros como sustituto de
la pila. La continuación requiere una representación explícita de esos
argumentos/alineación y contratos con el consumidor completo.

`08258C` relee el contador `0x8C217958`, tabla `0x8C21795C`, stride 8; pasa
`r5=read32(read32(entry)+16)` y `r4=read32(entry+4)` a `0A2060`. Su consumidor
es bastante mayor y comparte `0C6338`. Recuperar primero la cadena `0x4000`
reduce una dependencia común, sin cambiar R01→R02 ni sustituir el objetivo por
wrappers fáciles.

## Hoja `0C6200`: contrato recuperado

API: `uni_a029_0c6200(selector, context, first, second)`, RAM ordinaria.

- Contexto cero: no lee/escribe RAM externa. El original conserva r0 entrante,
  que no está en esta firma; el C retorna cero sin prometer equivalencia de r0.
- No nulo: lee actor en `context+0x10`. Este actor debe estar mapeado en RAM.
  Si su byte `+0x5A8` es `>=3`, no modifica el actor y retorna `0x5A8`.
- Con capacidad: lee descriptor `actor+0xDC` (el side derivado solo se guardaba
  en pila), relee contador byte `+0x5A8`, y activa bit 0 de `actor+0x59C`.
- En slot `actor+0x5AC + count*12` escribe selector u16, contexto u32 en `+4`,
  first u16 en `+8`, second u16 en `+10`. No modifica el hueco `+2/+3`.
- Relee contador, lo incrementa con store byte y retorna `0x5A8`.

Conservar la lectura del descriptor y las relecturas aunque parezcan redundantes.
Se guardan solo los 16 bits de los tres argumentos word, incluidos valores con
bits altos envenenados. El actor se mantiene en una variable local como en la
pila original: un slot puede pisar `context+0x10` sin cambiar el destino de los
stores posteriores. No se añade un registro de CPU ni contrato de ciclos/IRQ.

## Pruebas ejecutadas

El harness admite ahora cuarto argumento explícito para r7; todas las llamadas
anteriores conservan valor por defecto cero. El diferencial usa instrucciones
de la ROM, no solo una transcripción emitida del mismo cuerpo.

`artifacts/a029-record-directed.log`: **393236 casos** sin skips de dispositivo:

- 131072: los 256 contadores byte × 256 flags iniciales × objetos P1/P2,
  con bits altos de selector/first/second envenenados.
- 262144: los 65536 selectores u16 × contadores `0,1,2,3`; first y second
  varían con selector para comprobar los tres campos, incluyendo truncamiento.
- 20: contextos nulo y solapados con slots, con cinco contadores frontera.
  Los **cinco casos nulos** comparan accesos/memoria pero no r0.

Se comparan accesos externos ordenados, bytes externos escritos, ventana del
actor y retorno definido. Los filtros siguen siendo los del harness: lecturas
de offset `>=0x110000`; pila privada excluida. Se comprueba preservación ABI
del **original** (SP/PR/GBR, r8–r14, banco/FPU), no contexto scratch/ciclos/IRQ
del C semántico. Un acceso no RAM en esta matriz falla en vez de sumar un PASS.

La suite completa pasa **22820639 comparaciones, `skipped=1`**, incluidos los
393236 casos nuevos y los cinco caminos A029 existentes. El bloque omitido
necesita el fixture histórico ausente; no es una exclusión nueva de la hoja.
Log: `artifacts/a029-record-resolvers-final.log`. El
[reporte retenido](a029-record-verification-2026-10-24.json) conserva salida,
conteos, exclusiones de r0 y hashes de código C, harness, ejecutable, ROM y
manifiesto. Las pruebas Python del inventario/driver pasan **7/7**.

## Receta

```powershell
cmake --build build/recomp-win-window --target kofxi_verify_uni_resolvers --parallel 3
$env:KOFXI_VERIFY_A029_RECORD_ONLY='1'
build/recomp-win-window/kofxi_verify_uni_resolvers.exe decrypted/ax3201p01.fmem1.dec
Remove-Item Env:KOFXI_VERIFY_A029_RECORD_ONLY
build/recomp-win-window/kofxi_verify_uni_resolvers.exe decrypted/ax3201p01.fmem1.dec
tools/window-sdk/python312/python.exe scripts/kofxi/inventory_a029_dependencies.py --generated-source build/recomp-win-window/games/kofxi/gen/kofxi.cpp --downstream-address 0x8c0c6338 --downstream-address 0x8c0c6200 --downstream-address 0x8c0a2060 --out artifacts/a029-resource-chain-repeat.json
tools/window-sdk/python312/python.exe -m unittest discover -s tests -p 'test_a029*.py'
```

Usar entorno `vcvars64.bat` en Windows. Build:
`artifacts/a029-record-build.log`. El selector dirigido ejecuta también la matriz
de la cola anterior antes de terminar; retirarlo para la suite completa.

## Continuación y límites

La hoja se recupera para desbloquear `0C6338`, no como aceptación de partida.
Faltan consumidor y drenaje completos, su composición y captura de entradas
naturales. Los seis puentes siguen presentes en A029 C; R01 no se cierra.
No se activa un override ni se modifica la evidencia de los lotes anteriores.
