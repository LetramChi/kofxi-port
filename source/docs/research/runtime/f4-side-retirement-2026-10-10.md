# F4: retiro de un registro de lado

Se recuperaron en C `0x8C0CEC4A`, `0x8C0CEE14`, `0x8C0CEEC4` y
`0x8C095732` en `decomp/kofxi/src/uni.c`. No están activadas en el boot.

## Contrato recuperado

`0CEC4A` trunca el argumento a byte, limpia `27CBAE + lado*504`, borra
su bit en `27CB5D` y lo pone en `27CB5E`. Llama, en orden, a `0CEE14`
y `0CEEC4`, escribe las palabras cero y 59 en `27CA92` y `27CA94`,
llama a `095732` y pone el bit `lado+2` en el byte `27CA8C`.
Los desplazamientos conservan el módulo 32 de SHAD; la escritura final
trunca a byte. No se impone una cota artificial de dos o cuatro lados.

`0CEE14` consulta el umbral largo `0EB008` con el valor del registro
`27CBE8 + lado*504`. Si no hay coincidencia (índice 10), retorna sin
escribir. En caso contrario pone el bit 0 en `27D384+lado`, guarda el
índice en `36A464+lado`, limpia el byte `36A348+lado*80` y tres palabras
en `36A47C/36A474/36A46C + lado*2`, en ese orden.

`0CEEC4` consulta el umbral de palabra `0EB054` con `27CBB8+lado*504`.
La misma regla de rechazo se aplica. Cuando coincide pone el bit 1 en
`27D384+lado`, guarda el índice en `36A468+lado` y limpia el byte
`36A348+lado*80`. No limpia las tres palabras del otro helper.

`095732` escribe el byte 3 en `27CB6C+lado`.

## Comprobación

La matriz añadida a `kofxi_verify_uni_scene_transition` ejecuta cada una
de las cuatro funciones con los 256 índices byte y cuatro configuraciones
de tablas/argumentos (aceptación, rechazo y límites de signo), con bits
altos `A511` en el argumento. Usa el intérprete SH-4 con sus callees reales.
Compara el orden, ancho y valor de los accesos externos y los 16 MiB de RAM,
exceptuando exclusivamente `0x8C00D000..0x8C00E000`, la región de pila privada
del fixture. Incluye solapamientos entre arrays para índices grandes.

El resultado de ejecución y hashes se conservan en el JSON acompañante.
No demuestra ABI de CPU, ciclos, interrupciones, ejecución temporal durante
Arcade ni la equivalencia del dispatcher completo. No se asigna ganador ni
significado de round/stage a estos registros sin esa evidencia.
