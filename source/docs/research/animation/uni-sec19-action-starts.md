# Sec19: acciones y frames iniciales observados

La sonda `scripts/probe_sec19_animids.py` verificó la fórmula del índice de
Sec19 contra los registros conocidos de Ash:

```text
animDataPtr = sec19_base + 0x10 + u16[sec19_base + 0x12 + actionID*2]
```

Resultado de Ash: **22/22** entradas conocidas apuntan al registro esperado de
Sec19. Los registros contienen los `animID` iniciales observados para esas
acciones, incluyendo las rutas especiales conocidas (`actionID 186` y `188`).

La búsqueda posterior de una tabla directa `animID → frame inicial` en las
secciones distintas de Sec10, Sec11, Sec13, Sec15 y Sec22 no encontró
candidatos con cobertura suficiente. Esto confirma la ruta `actionID → Sec19 →
animID`, pero no resuelve la tabla global que podría explicar los `frame_id`
fuera del pool local de Sec11.

El resultado de Oswald también verificó su conjunto de 23 entradas conocidas,
pero este informe usa Ash como referencia principal.
