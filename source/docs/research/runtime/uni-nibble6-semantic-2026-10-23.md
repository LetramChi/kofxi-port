# UNI extra 6 y auxiliar: recuperación semántica

## Implementación

Se recuperaron en `decomp/kofxi/src/uni.c`:

- `uni_extra_scaled_pair_relative`, entrada original `8c083c20` (200 bytes).
- `uni_extra_multiply_parts`, auxiliar `8c0840fa` (66 bytes).

Son APIs semánticas de C, aún **sin override runtime**. No modelan las
escrituras de stack, registros, polls de IRQ ni retornos no locales originales.
No aumentan las seis aceptaciones runtime obtenidas anteriormente.

## Contrato semántico

El handler lee primero un s16 incondicionalmente. Para modo bajo 1/2:

1. Limpia +0x28/+0x2c, escribe el primer s16 ×256 en +0x18/+0x1c y
   limpia +0x20/+0x24 y +0x40/+0x44.
2. Lee el segundo **u16 después de esas escrituras**, lo multiplica por dos
   y lo guarda en +0x34/+0x38. El orden importa con stream/destino solapados.
3. Escribe flag **2** en +0x30/+0x31.
4. Recarga el factor y el valor desde destino; llama al auxiliar y guarda
   el resultado en +0x18/+0x1c.

Otros modos no leen el segundo operando ni escriben destino. El retorno es
siempre cuatro bytes, incluso en esos modos.

El auxiliar conserva tres productos módulo 2³² y trunca por separado:

```text
high = sign_extend_16(value >> 16)
middle = (value >> 8) & 255
low = value & 255
result = high*factor + ((middle*factor mod 2^32) >> 8)
                     + ((low*factor mod 2^32) >> 16)   [mod 2^32]
```

No se reemplaza por un producto único de 64 bits. Para `value=0xff` y
`factor=0xffffffff`, el original produce `0xffff`; el producto único desplazado
produce `0xfeffff`. Ese ejemplo cubre el auxiliar general; los argumentos que
forma naturalmente el handler tienen un dominio más restringido.

## Verificación ejecutada

El nuevo target `kofxi_verify_uni_extra_relative` interpreta las instrucciones
de la ROM con `call_translated=false` y compara contra el C:

- **151162 casos aritméticos**: límites, barridos de 16 bits y 20000 pares
  pseudoaleatorios del dominio general de 32 bits.
- **265994 casos del handler**: todos los valores del primer operando y todos
  los del segundo en barridos separados, ambos modos activos, modos inactivos,
  aliases de modo y RAM P1/P2, y once posiciones de solapamiento entre stream y
  destino. Compara accesos ordenados, retorno y los 4096 bytes de RAM externa.

Los barridos no son el producto cartesiano de ambos operandos. Los casos
dirigidos sí combinan cinco límites de cada uno. Las direcciones de stack
quedan separadas del fixture y se excluyen del contrato semántico.
El oráculo comparte el runtime actual: no demuestra CPU independiente.

[Resultados, logs e identidades](uni-nibble6-semantic-2026-10-23.json).

## Siguiente contrato necesario

El cuerpo original guarda r8 y PR y reserva 16 bytes (24 bytes propios);
el auxiliar reserva otros 20. Hay un poll de entrada al handler y otro al
auxiliar, dos sitios BSR y restauraciones de PR/r8. Antes de activarlo se
necesitan pruebas de registros, stack solapado, MMIO con PC de instrucción,
IRQ/RTE en ambos niveles y retornos no locales, y después replay con contador
positivo. El corpus natural contiene 45 llamadas, ninguna en modo 2; las
pruebas semánticas ya cubren ese modo, sin reemplazar las pruebas ABI faltantes.
