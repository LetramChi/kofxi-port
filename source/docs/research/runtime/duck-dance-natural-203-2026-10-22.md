# Duck Dance: reproducción corta de la entrada natural a 203

Origen: captura manual `20261022T225839.946421Z`, frames 3506..3520.
Se trasladaron sus pulsos al escenario
`recomp/scenarios/duck-dance-natural-203.toml`, sin forzar una acción.

## Configuración y resultado

`artifacts/versus/duck-dance-natural-203-01`, seed 1, P1 Duck King/Athena/Oswald,
P2 Kula/Athena/Oswald, órdenes ABC, líderes 1; baseline `KOFXI_C_FUNCS=none`.
El control de recursos fija medidor 336 en frame 95. P2 permanece inmóvil.
Binario SHA-256:
`40240118508ecb81465d29050e0a79170f925530c06b5637ec2475d2b1ec4381`.

| Frame de pelea | Entrada / resultado |
|---:|---|
| 100..102 | down |
| 103 | liberado |
| 104..107 | down |
| 108..114 | HP+HK+E (máscara 515), sin down |
| 110 | acción 203, medidor todavía 336 en la muestra |
| 111 | medidor 224: consumo observado de 112 |
| 253 | vuelve a acción 0, medidor 224 |

Corrida completa: ready 6091, 360 frames de pelea, exit 0, sin errores del
escenario. La acción 203 dura 143 muestras consecutivas (110..252).
Existen capturas de RAM en 90, 120, 200 y 330. Esta vez no hubo ataque del
rival que interrumpiera la danza, como sí ocurrió en la grabación manual.

El escenario confirma una ruta natural por pad hacia 203 y mide el consumo de
super que había observado el usuario. No prueba que esta temporización sea la
única válida ni cierra la entrada natural a 206/207. No contiene comparación C
contra guest: es baseline para localizar esa otra ruta y para regresiones.

## Reproducir

```powershell
$env:KOFXI_C_FUNCS = 'none'
& .\tools\window-sdk\python312\python.exe scripts/run_recomp_versus.py --headless --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --scenario recomp/scenarios/duck-dance-natural-203.toml --out artifacts/versus/duck-dance-natural-203-NUEVO
```

No se necesitan más pruebas de ventana para obtener este movimiento.
