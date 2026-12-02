# R01 — `0A2060`: Holly, FPSCR activo e IRQ del backedge

Fecha:2026-10-25. Base publicada:`8f5b609`. Continúa el
[cuerpo aislado](a029-event-dispatch-register-body-2026-10-25.md), sin cambiar
el C mantenido ni activar su adaptador en producción. **No cierra R01.**

## Dominio y evidencia

`EventHollyFixture` posee DMAC, SysBlock y PVR reales del runtime, en reset,
además de System/G2 existentes. No son valores MMIO constantes, stubs ni
capturas de hardware. No se instala placa AW, BIOS, renderer o audio ficticio.
Snapshot SHA256:`a9ef445c7a1900cba292a5738ccc6c4395843594ac5807235b791c78c3eb5f04`;
emitido:`acf31e67e70827430bca882940d1a92935cfe7ad92f84c9a442631df7ee7d7f5`.
ROM y snapshot no se publican.

Las sondas originales usan la puerta inicial abierta, CPU/contexto sintéticos y
el mismo intérprete/runtime; no constituyen referencia CPU independiente.
Se conserva el [JSON histórico](a029-event-dispatch-probes-2026-10-25.json).

| Límite por ejecución/callee | Sin rechazo | Rechazo | Límite | Fault |
|---|---:|---:|---:|---:|
| 100000 | 95 | 84 | 77 | 0 |
| 1000000 | 170 | 85 | 1 | 0 |
| 5000000 | 171 | 85 | 0 | 0 |

Los 50 faults históricos se resuelven al mapear los dispositivos reales;
`030E` termina con1320909 instrucciones: no era una ruta muerta.
[JSON Holly](a029-event-dispatch-holly-probes-2026-10-25.json), SHA256
`6c7aa3380e9e7ac0bd8ceb7446a2c265abe3239187f54af94f6056bd86bb7d84`,
retiene hashes de los tres logs finales, incluyendo campos FPSCR/bucle/FMAC.

## Diferencial ampliado

Los256 descriptores completos × tres variantes dan768 comparaciones. Emitido y
C exigen Ctx completo (incluido `next_event`), ciclos, RAM16MiB, VRAM8MiB,
ARAM2MiB, accesos ordenados con PC, contextos de polls/callees, G2,
registros/counters DMAC/SysBlock/PVR y stream TA, con reloj scheduler crudo.
Se alcanzan41 sitios del cuerpo,42 destinos reales y96 llamadas tipo5 con
puntero al frame verificado. No se modifica el conjunto de38 callees originales.

La tercera ejecución original conserva **seis diferencias de reloj scheduler y
dos de `next_event`**; el resultado agregado es **PARTIAL**. Para0500 variantes1/2,
`next_event` emitido8590131933 frente a8590144644; en variante1 el reloj es
8590129799 frente a8590131962, aunque ciclos CPU8590132096 coinciden.
Último poll emitido032E60 frente a0A3450 del intérprete.0706..0709 conservan
la diferencia histórica079918@25432 frente a07993A@25461.
La clasificación de `next_event` usa copias diagnósticas, no cambia resultados
crudos ni hace pasar la puerta de Ctx completo o aceptación temporal.

## FPU y backedge

[JSON FPU](a029-event-dispatch-fpu-probes-2026-10-25.json), SHA256
`e7a6674c2e23fc4f02c60bf1bf3f8ce22aa2aa152825a962a8f98afd7c7e4f1c`:
15 máscaras de peso1..15 en bits20..23, descriptor tipo1/índice0, para cada
combinación PR/SZ (`0`, `80000`, `100000`, `180000`).60 terminaciones originales,
sin faults/límites; en PR/SZ0 hay8 sin rechazo y7 rechazos; las otras45 no rechazan.
Cada sonda ejecuta un FMAC y entra al bucle tantas veces como la posición del
primer bit activo. Se comprueban los cuatro callsites259E/25BA/25F2/260E.

Las60 fixtures × tres variantes dan **180 comparaciones** completas de emitido/C
y arquitectura del intérprete, sin diferencias de reloj/deadline observadas.
PR/SZ se mantienen activos, junto a variantes FR/XF/FPUL y alias/frame guest.
Los pares SZ conservan accesos plain high/low sin PC etiquetado (PC0), no se
normalizan para compararlos. Esto prueba el contrato del runtime actual; no la
validez física SH-4 de codificaciones FMAC bajo PR1 ni todos los modos FPSCR.

`--backedge`:15 máscaras × retorno normal/cambio SPC = **30 casos**,30 entregas
reales TMU y15 salidas no locales. Al observar el store etiquetado0A2572 se
programa el TMU real (TCNT0=0, UNIE, TSTR), sin inyectar directamente el pending;
se exige que el primer poll posterior sea0A2578. El handler modifica r8/FR2/FPUL
y usa `LDC r8,SPC` para la salida real, no PR guardado en el frame. Se comparan
estado completo, scheduler, memoria/accesos-PC, polls/callees y ciclos MMIO.

## Receta reproducible

Desde `vcvars64.bat`, raíz del repositorio:

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_event_dispatch kofxi_study_uni_a029_event_dispatch --parallel 8
build\recomp-win-window\kofxi_study_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --scan --system-holly --max-steps 5000000
build\recomp-win-window\kofxi_study_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --scan-fpu --system-holly --max-steps 5000000 --fpscr 180000
build\recomp-win-window\kofxi_verify_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --holly
build\recomp-win-window\kofxi_verify_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --fpu
build\recomp-win-window\kofxi_verify_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --backedge
python -m unittest scripts.kofxi.test_event_dispatch_scan
ctest --test-dir build/recomp-win-window --output-on-failure
```

Repetir el scan Holly con100000/1000000 y el scan FPU con0/80000/100000.
Los scripts `summarize_event_dispatch{,_fpu}_scan.py` consumen estos logs,
`--snapshot`, `--generated-source` y `--out`; el primero acepta `--holly`,
`--holly-long`, `--holly-full`; el segundo los cuatro logs posicionales.
El exportador fija ambos hashes, genera solo referencia/fixtures; no regenera C.

Regresiones: los cinco tests nuevos pasan; los tres perfiles históricos se
reparsean idénticos. CTest:8 pasan/1 omitido. Descubrimiento Python amplio:40
tests,38 pasan/2 errores preexistentes en `test_dispatch_tools`: invoca
`gen_dispatch.render` con4 argumentos, mientras HEAD exige6. No se ocultan ni
se cambia esa API fuera de alcance. Un intento de link durante una regresión
activa falló LNK1104 por el ejecutable en uso; se repitió tras su terminación.

## Puertas todavía abiertas

### Corte final de regresión

Logs locales `artifacts/a029-dispatch-final-<modo>-20261025.txt`; hashes SHA256:

| Modo | Resultado | SHA256 |
|---|---|---|
| base |465 casos/4381 controles;4 diferencias de reloj del intérprete |`8210360f3bfc5bf7c904cfa1f39d6aad85f0e686eefd569020c45a5ab2acba6e`|
| irq |576 casos/42 entregas/18 salidas |`10073ccc132c5eda7a38abd8ea7ca0d05b5c599fb9873bf4e0d70262bfd14605`|
| ops |10976 primitivas |`1b9c288ad9c4c9d576f4a0faa23c8709378d57d691ecb97cab231dca1e6aa417`|
| holly |PARTIAL:768 casos/7376 controles;6 relojes/2 deadlines distintos |`5e4d90e6cd9519921f18109fc5317335e7bea98371472aa9ed2caf52088cae0a`|
| fpu |180 casos/1779 controles;0 relojes/deadlines distintos |`cace39790846c2925b84727f34099430958b35c0a6a524a1c329ebb042ba8d43`|
| backedge |30 casos/30 IRQ/15 salidas SPC |`43caaf7b5749d44fa1cf42151d70366f1017dc27db01df3175f19dccb515a613`|
| ctest |8 pass/1 skipped |`770914054c207e21df0e0c8073ef153704c78b699d5261497ec190b697d9409e`|

El aumento de controles de base3916→4381 y Holly6608→7376 corresponde a una
mutación negativa del PC de acceso por caso. No representa rutas nuevas.
En `--fpu` la primera línea genérica se llama `dispatcher_holly` porque usa
ese entorno; la segunda identifica `dispatcher_FPU=180`, no son casos sumables.

### Trabajo pendiente

No hay registro runtime, nuevo replay natural, resume interno ni aceptación
independiente.08258C continúa llamando0A2060 original; los cinco bridges
semánticos permanecen. Faltan cobertura restante (incluidos sitios no observados),
cierre transitivo y puerta temporal R04. El siguiente trabajo sigue siendo
cobertura/integración justificada de0A2060 antes de076808/078F80, no declarar
R01 completo por estos PASS dirigidos.
