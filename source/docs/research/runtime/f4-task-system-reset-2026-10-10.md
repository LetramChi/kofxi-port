# F4: reinicialización del sistema de tareas

Se recuperaron en C `0x8C079850` y su dependencia `0x8C022BC8` en `uni.c`.
El callback `0D1D60` llama a `079850` directamente y también por la cadena
`0DB304`; aquí se verifica la rutina aislada, no el callback completo.
No hay activación nueva en el boot.

## Contrato

1. Para los 256 registros de 52 bytes, limpia el byte `18FC66+i*52` y
   escribe el puntero `18FC44+i*52` en `193044+i*4`, alternando ambas
   escrituras por registro.
2. Limpia dos palabras largas por cada una de las 256 filas de ocho bytes
   que comienzan en `18F444`.
3. Llama al relleno de palabras largas `022BC8(193448, 0, 20202)`.
   La cantidad cuenta palabras de cuatro bytes: **0x80808 bytes**, hasta
   `213C50` exclusivo. No es una llamada a memset con longitud `20202` bytes.
4. Escribe largo cero en `193448`, largo `80808` en `19344C`, el puntero
   `193448` en `213C50` y palabra cero en `193444`, en ese orden.

Todas las direcciones abreviadas tienen prefijo `0x8C`. El relleno conserva
el do/while original: decrementa antes del store, avanza cuatro bytes y
repite mientras count sea distinto de cero. El argumento cero provocaría
wrap del contador; esa ruta no se ejecuta ni se verifica en este lote.

## Evidencia

Pasaron **ocho patrones iniciales de RAM**, comparando contra el intérprete
SH-4 y su relleno real. Cada caso compara las **132.614 escrituras externas
ordenadas**, incluidos ancho/dirección/valor, y los 16 MiB de RAM completos
salvo el intervalo de pila privada del fixture `8C00D000..8C00E000`.
Los patrones varían todos los bytes de `18F440..213C58`, incluidas zonas
preservadas y vecinos del heap. Las ocho ejecuciones terminaron normalmente.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec --task-reset
```

El JSON acompañante conserva resultados y hashes. Se certifica la composición
semántica de esta reinicialización con la cantidad real `20202`; no el dominio
completo del relleno, ABI, ciclos o IRQ. El resto de dependencias de `0D1D60`,
su composición completa y el alcance general de F4 permanecen pendientes.
