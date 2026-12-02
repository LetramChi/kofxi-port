# La barra de super: dónde está y cómo se llena (22-oct-2026)

> Frente pedido por el usuario: la barra se llena con especiales o con
> normales que conecten (hit o bloqueo), y el **taunt** (personal action) le
> da barra al **oponente**. Todo eso queda medido:
>
> ```text
> barra = equipo + 0x38        (el mismo bloque donde viven vida/stun/guardia)
>
> golpe normal que conecta (hit o bloqueo) -> +<daño base> al atacante, +1 al defensor
> taunt (acción 270, botón START)             -> +16 al OPONENTE, nada al taunter
> ```

## 1. Dónde está

La barra vive en el **bloque de equipo**, en el offset **0x38** (relativo a
`0x8C27CBA4 + lado×0x1F8`, la base que usa la sonda). Es decir, en el mismo
bloque donde el visor lee la vida, el stun y la guardia de cada punto
(`+0x150 + punto×0x20`). En la base del versus (`kTeam = 0x8C27CB54`) eso es
`kTeam + 0x88` → **0x8C27CBDC** (P1) y **0x8C27CE24** (P2).

Se encuentra con la traza de recursos de equipo
(`KOFXI_UNI_TEAM_RESOURCE_TRACE=1`), que el propio probe documenta como el
instrumento para "buscar un recurso (skill bar)".

**Ya está en el muestreo del arnés**: `versus.cpp` publica la barra como
campo `meter` de cada jugador, así que se ve en cualquier corrida:

```text
f 6088  P1 meter=0  hp=112 | P2 meter=0  hp=112
f 6169  P1 meter=14 hp=112 | P2 meter=1  hp=98
```

## 2. Cómo se llena

`scripts/measure_super_meter.py` monta un escenario, mide la barra de los dos
lados y lo contrasta con la traza de daño.

| escenario | barra P1 | barra P2 |
|---|---:|---:|
| idle | 0 | 0 |
| Ralf golpea a Oswald (botón `b`, base 14) | **+14** | **+1** |
| Ralf golpea a Oswald (botón `c`, base 16) | **+16** | **+1** |
| el mismo golpe, **bloqueado** (botón `a`) | **+2** | **+1** |
| el mismo golpe, **bloqueado** (botón `b`) | **+3** | **+1** |
| **taunt** de P2 (acción 270) | **+16** | 0 |
| **taunt** de P1 (acción 270) | 0 | **+16** |
| super de P1 | 0 | 0 |

De aquí salen las reglas:

1. **Un normal que CONECTA da al atacante el daño base del golpe** (el campo
   0x02 del registro que usa la acción: 14 → +14, 16 → +16).
2. **Un normal que se BLOQUEA da al atacante mucho menos** (+2 con el botón
   `a`, +3 con el `b`): el bloqueo no cuenta como daño, así que la barra
   apenas sube. Cuál es exactamente el número (un campo del registro, o un
   valor fijo por tipo de golpe) **no está cerrado**: con el botón `a` da 2 y
   con el `b` da 3, y los dos golpes bloqueados no tienen el mismo registro.
3. **El defensor que recibe el golpe gana 1** (también cuando bloquea).
4. **El taunt da 16 al oponente**, y el taunter no gana nada.

## 3. El taunt

El "personal action" es la **acción 270** y se dispara con el botón `start`
(`START` en el mapeo del arnés). Dura unas 88 frames y no produce ninguna
escritura en la barra del taunter: su único efecto medido es **+16 en la
barra del rival**.

```bash
python3 scripts/measure_super_meter.py --case taunt_p2
```

## 4. Lo que queda abierto

- **El tope y la caída de la barra**: no se ha medido. Con 14 por golpe
  harían falta varios golpes para llegar al tope, y en el modo versus del
  arnés las peleas son cortas.
- **La cantidad exacta de un golpe bloqueado** (+2 con el botón `a`, +3 con
  el `b`): falta comparar más golpes bloqueados para decidir si es un campo
  del registro del atacante o un valor fijo por tipo de golpe.
- **Los especiales**: el super de P1 **no** tocó la barra en la medición
  (0 → 0). O bien el super no cuesta barra en esta build, o bien la consume
  en el mismo frame en que se rellena, o bien hay una barra aparte para el
  MAX mode. La regla que dice el usuario ("se llena haciendo movimientos
  especiales") no se ha podido confirmar con el super: falta un especial que
  **no** sea super para ver si rellena.
- **Si la barra es del equipo o del personaje activo**: el offset está en la
  cabecera del equipo, no en el bloque por punto, lo que apunta a la barra del
  personaje activo (como se ve en pantalla). No se ha medido el caso de
  cambiar de líder con barra llena.
- **El gasto**: no se ha observado ninguna resta de barra (ni con el super),
  así que la regla de gasto sigue sin confirmar.

## 5. Herramientas

```bash
# la barra de los dos lados en un escenario
python3 scripts/measure_super_meter.py --case hit

# la hunts de campos que se comporten como una barra
python3 scripts/hunt_super_meter.py
```

## Nota de método

Todas las capturas son del **recomp**. La barra no se ha visto en pantalla
(aquí no hay display): es el valor de RAM que la escribiría, y su
comportamiento —crece con el daño base, +1 al que recibe, +16 al oponente
del taunt— es el que se ha medido.

> **Actualización (22-oct-2026, tarde)**: la barra **ya se ha visto en
> pantalla**. Con el arnés visual (ver
> `visual-harness-headless-2026-10-22.md`) se capturó el frame 6165
> (`meter = 0`, barra vacía) y el 6175 (`meter = 14`, barra con un segmento
> azul) del mismo combate: el HUD dibuja exactamente este campo. La nota de
> arriba queda donc superada en ese punto; el resto (tope, caída, gasto) sigue
> abierto.
