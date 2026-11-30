# Nibble 1 de UNI: contrato de reset de canal

## Aceptación opt-in

El replay completo termina normalmente con **5228 entradas y 5228 retornos**
del cuerpo C, coincidiendo con el conteo de cobertura previo. Conserva los 23
campos de los 3651 frames, los 19 binarios (incluido RAM/CPU al frame 3650) y las
huellas de los 3360 renders. El control usa el mismo ejecutable con
`KOFXI_C_FUNCS=none`. [Informe integrado](uni-nibble1-integrated-replay-2026-10-23.json).

El inventario conserva esta aceptación por dirección y corpus, sin activar el
handler por defecto ni con `all`. No implica aceptación universal de todos los UNI.

La ejecución conjunta con `uni_extra_scaled_channel16` también conserva el replay,
los 19 binarios y los 3360 renders: 5228 entradas/retornos del nibble 1 y 13 del
nibble 5. [Comparación de composición](uni-nibble1-5-composition-2026-10-23.json).

## Evidencia previa y cuerpo recuperado

El helper semántico `uni_extra_reset_channel` (`8c083966`) ya figuraba comparado
en la cadena Ash. La captura Duck/Gato posterior observa 5228 llamadas a este
handler, con modos bajos 0/1/2. El avance nuevo es la variante que conserva
registros, stack, ciclos y accesos del runtime: `uni_extra_reset_channel_regs`.
No se suma otra dirección original al inventario por tener ambas variantes.

## Contrato

- Reserva 12 bytes. Guarda stream en `SP+8`, destination en `SP+4` y el modo
  bajo en `SP+3`; restaura SP al salir. El stream nunca se dereferencia.
- Modo 1 limpia destination `+28/+18/+20/+40/+34` (hex) y escribe 1 en `+30`.
- Modo 2 limpia `+2c/+1c/+24/+44/+38` y escribe 1 en `+31`.
- Los demás modos no escriben destino, pero conservan los accesos del prologue.
- Devuelve r0=0 y conserva los efectos sobre temporales y T. Las recargas de
  destination no se sustituyen por un puntero local inmutable.
- Las cuentas del runtime son 37/39/18 ciclos para modo 1/2/otros; no son una
  medición independiente del SH-4.

El adaptador de extras se comparte con el nibble 5 mediante un template con
dirección y cuerpo C explícitos. Mantiene el polling de entrada sobre el Ctx vivo,
los deltas sobre el reloj de 64 bits y los tags de cada acceso de memoria.

## Comparación dirigida

Pasan 397992 casos semánticos, 864 de registros/stack, 160 de API RAM/MMIO y
otros 160 por el adaptador vivo. Se compara RAM completa en las pruebas de
registros y puente. El PC del RTS y el destino de retorno de la API se verifican
separadamente, según sus convenciones.

Pasan además 288 combinaciones de prioridad/máscara/BL/pending/deadline/modo,
con 12 IRQ/RTE reales por ruta, y cuatro retornos no locales inducidos por un
observador. Las dos suites del nibble 5 vuelven a pasar tras compartir el
adaptador. [Resultados y hashes](uni-nibble1-contract-2026-10-23.json).

La opción `KOFXI_C_FUNCS=uni_extra_reset_channel` solicita únicamente este
reemplazo y registra entradas/retornos. No se activa por defecto ni con `all`.
La aceptación integrada se registra por separado tras comparar el replay.

```powershell
build/recomp-win-window/kofxi_verify_uni_extra_scaled_channel16.exe decrypted/ax3201p01.fmem1.dec --reset
build/recomp-win-window/kofxi_verify_uni_extra_entry_irq.exe decrypted/ax3201p01.fmem1.dec --reset
```

Estas pruebas usan instrucciones originales ejecutadas por el intérprete del
runtime; comparten helpers de CPU. No cierran EQ-01, todos los dispositivos/MMU,
excepciones por accesos inválidos ni todas las rutas UNI.
