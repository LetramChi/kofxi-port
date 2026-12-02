# Stun Gauge: valores, recuperación y escape (10-nov-2026)

**Alcance:** medir la stun gauge (112), el stun por ataque con multiplicador y
RNG, la recuperación y la secuencia óptima para salir del stun. Datos del
recomp.

## Respuesta corta

- La gauge es el campo **`stun`** del slot: `team + 0x150 + slot*0x20 + 0x08`;
  empieza en **112**.
- El stun por ataque es el **campo 6 del registro − 1** (ya validado 15/15 en
  [`uni-hitstun-static-2026-10-20.md`](uni-hitstun-static-2026-10-20.md)),
  multiplicado por la **resistencia de stun** del receptor y redondeado hacia
  abajo, con un RNG de 0..−2.
- Se recupera **+1 cada ~17 frames** si no te golpean (más rápido que la
  guardia).
- A 0: knockdown inmediato; al levantarse empieza la acción **296** (stun) de
  **301F** (~307F con margen).
- **Escape:** cualquier mash de **1 input por frame** baja la stun de **307F a
  61F**. Cada input quita 4F; el máximo práctico es un cambio por frame.

## Stun por ataque

Fórmula:

```text
stun = floor( (campo 6 del registro del ataque − 1) × multiplicador del receptor )
       + random(0, −1, −2)
```

El `random` no se acumula: el resultado final varía entre 3 valores
(base, base−1, base−2). La tabla completa de `campo 6 − 1` por acción está en
[`uni-hitstun-static-2026-10-20.md`](uni-hitstun-static-2026-10-20.md)
(Ash/Shen, 15/15 contra runtime) y en `scripts/uni_combat_tables.py` para los
40 personajes.

Comprobación del multiplicador con Ash 94 (campo 6 −1 = 13):

| Defensor | Multiplicador | Cálculo | Stun medido |
|---|---:|---:|---:|
| Gai | **0.95** | 13 × 0.95 = 12.35 → 12 | **12** |
| Benimaru | **1.05** | 13 × 1.05 = 13.65 → 13 | **13** |
| Oswald | 1.02 | 13.26 → 13 | 13 |
| Gato | 1.00 | 13 | 13 |

El multiplicador **sí se aplica** en el recomp; la diferencia 12/13 entre Gai
y Benimaru lo confirma.

## Recuperación

Tras un golpe (Ash 94 contra Gai, stun 112→100):

| Frame | Stun |
|---:|---:|
| 109 | 100 |
| 127 | 101 |
| 144 | 102 |
| 161 | 103 |
| 178 | 104 |
| 196 | 105 |
| 213 | 106 |

**+1 cada ~17 frames**. La guardia recupera más lento (+1/36).

## Stun y escape

P2 con la stun forzada a 1 y Ash 94 conectando: la gauge llega a 0 y P2 entra
en:

- **322** (knockdown/reacción) 109–136,
- **298** (levantarse) 169–192,
- **296** (stun) 193–499.

Duración base de la acción 296: **307F** (301F + margen).

Mash desde el frame 193, cambiando un input **cada frame**:

| Patrón | Duración de 296 | Reducción |
|---|---:|---:|
| sin mash | **307F** | — |
| direcciones (izq/der/arriba/abajo) | **61F** | 246F |
| botones (A/B/C/D/E) | **61F** | 246F |
| dirección + botón | **61F** | 246F |
| START solo (mantenido) | **307F** | 0 |
| START / izquierda alternos | **62F** | 245F |

Los de direcciones/botones/mixto empatan: el motor cuenta **un input por
frame**; no se cobran dos por llevar dirección+botón. **START cuenta como
input, pero solo en el flanco de pulsación**: mantenerlo pulsado cada frame no
genera un input nuevo (307F); alternarlo con otra dirección/ botón sí (62F). Cada input quita **4F**; como el tiempo natural también
corre, la stun se va en ~61F (301/5 ≈ 60).

**Secuencia ideal:** alternar cualquier input distinto cada frame (por ejemplo
izquierda, derecha, arriba, abajo, …). No hace falta buscar diagonales: en este
build un diagonal+botón contó como un solo input, igual que un cardinal. Si el
original cuenta el diagonal como dos, allí sí sería mejor; el recomp no lo
reproduce.

## Lo que queda pendiente

- **Lockout de ~6s** tras un stun: el usuario lo describe; no se ha medido con
  un segundo golpe dentro/fuera de la ventana.
- **Super freezes:** el usuario dice que no pausan la stun y que se puede
  mashing durante el freeze; no se ha probado.
- **Taunt/START:** medido. START cuenta 4F por **pulsación** (flanco), no por
  mantenerlo; alternado con otra entrada da 62F. En arcade con START el flanco
  también cuenta. El taunt de PS2 sigue siendo el mismo tipo de input.
- **Shift combos de 2 shifts:** el usuario dice que casi siempre stunean; no se
  ha probado.

## Artefactos

- Escenarios: `recomp/scenarios/stun-base.toml`, `stun-dir.toml`,
  `stun-btn.toml`, `stun-mix.toml`, `stun-startonly.toml`,
  `stun-startdir.toml`, `stun-value-gai.toml`, `stun-value-benimaru.toml`.
- El stun forzado usa `KOFXI_RAM_POKE=8C27CEA4:1:16@6048` (frame absoluto de
  invitado; el de pelea equivalente depende del `ready`).
