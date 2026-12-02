# Guion de Inputs para Captura de Runtime (KOF XI)

> Secuencia sistemática de movimientos para capturar el estado del juego en
> Flycast, cubriendo **todos** los frame_id de un personaje. Pensado para
> ejecutarse a mano (training mode) o, idealmente, vía un **driver de inputs
> determinista** (control USB / gamepad virtual) sincronizado con
> `scripts/capture_flycast_v3.py`. Ver `plan_estudio_flycast.md`.

## 0. Idea: loop cerrado determinista

```
TAS driver (vgamepad / Arduino)  ──inputs──►  Flycast (KOF XI, training)
        ▲                                            │
        │                                       lee RAM (16 MB)
        └──────────  orquestador  ◄──── capture_flycast_v3.py (estado por frame)
```

Para cada move del guion: (1) volver a neutral, (2) ejecutar el input, (3) el
capturador registra N frames etiquetados con el move. Resultado: dataset
`move → actionID → frame_ids → spriteOffset/hitboxes`, perfectamente etiquetado
y reproducible.

## 1. Botones y notación

| Botón KOF XI | Función | Sugerencia gamepad virtual |
|--------------|---------|----------------------------|
| **A** | Puño débil (LP) | X |
| **B** | Patada débil (LK) | A |
| **C** | Puño fuerte (HP) | Y |
| **D** | Patada fuerte (HK) | B |
| **E** (shift) | Tag / cambio de personaje | RB |

Direcciones en **notación numpad** (mirando a la derecha):
```
7 8 9      ↖ ↑ ↗
4 5 6  =   ← N →
1 2 3      ↙ ↓ ↘
```
Combinaciones: `AB` = roll/evade, `CD` = blowback (golpe de retroceso),
`BD` = quick shift. Comandos: `236`=QCF, `214`=QCB, `623`=DP, `41236`=HCF,
`63214`=HCB, `236236`/`214214`=supers.

## 2. Bloque UNIVERSAL (actionID ~0–100) — igual para los 40 personajes

> Estos son los movimientos compartidos (sistema). El dispatch de Sec5 es
> idéntico entre personajes para estos acts, así que **basta ejecutarlos una
> vez por personaje** (o incluso en uno solo) para cubrir el grueso del runtime
> universal. Hazlo con el **dummy cerca** salvo donde se indique "lejos".

| # | Input | Cubre | Espera (frames) |
|---|-------|-------|-----------------|
| 1 | (nada, quieto) | idle | 60 |
| 2 | `6` (mantener) | walk fwd | 40 |
| 3 | `4` (mantener) | walk back / guard | 40 |
| 4 | `2` (mantener) | crouch | 30 |
| 5 | `8` | jump up | 60 |
| 6 | `9` | jump fwd | 60 |
| 7 | `7` | jump back | 60 |
| 8 | `8` (tap corto) | hop / small jump | 40 |
| 9 | `2`,`8` | super jump | 60 |
| 10 | `66` (mantener) | run | 40 |
| 11 | `44` | backdash | 40 |
| 12 | `5A` `5B` `5C` `5D` | normales parado (cerca) | 30 c/u |
| 13 | (alejar dummy) `5A` `5B` `5C` `5D` | normales parado (lejos) | 30 c/u |
| 14 | `2A` `2B` `2C` `2D` | normales agachado | 30 c/u |
| 15 | `8`+`A/B/C/D` | aéreos j.A/B/C/D (salto normal) | 50 c/u |
| 16 | `9`+`A/B/C/D` | aéreos en salto fwd | 50 c/u |
| 17 | `CD` | blowback (parado) | 40 |
| 18 | `2CD` | blowback agachado | 40 |
| 19 | `8`+`CD` | blowback aéreo | 50 |
| 20 | `6C` / `6D` (cerca) | throw adelante | 60 |
| 21 | `4C` / `4D` (cerca) | throw atrás | 60 |
| 22 | `AB` | roll/evade adelante | 40 |
| 23 | `4`+`AB` | roll atrás | 40 |
| 24 | (recibir golpe del dummy) | hitstun / guard / knockdown | 90 |
| 25 | tras caída: `AB` o `2` | ukemi / quick recovery | 60 |
| 26 | `E` (con compañero) | tag / shift | 90 |
| 27 | en guardia: `4`+`AB` | guard cancel roll | 50 |

> Tip: ejecuta cada normal **dos veces** (cerca y lejos del dummy) — muchos
> personajes tienen versión "cercana" y "lejana" del mismo botón (acts distintos).

## 3. Plantilla por personaje (specials / supers, actionID 100+)

Estos varían por personaje. Por cada uno, ejecuta con sus 4 fuerzas y EX:

| # | Categoría | Input genérico | Notas |
|---|-----------|----------------|-------|
| S1 | Special 1 | `236A` / `236C` | + versión EX `236AC` |
| S2 | Special 2 | `214B` / `214D` | + EX `214BD` |
| S3 | Special 3 (DP) | `623A` / `623C` | anti-aéreo típico |
| S4 | Special 4 | `41236` o charge | varía |
| S5 | Command normal | `6A/6B/6C/6D`, `3C`… | golpes con dirección |
| DM1 | Super (DM) 1 | `236236A` / `236236C` | desperation move |
| DM2 | Super (DM) 2 | `214214B` / `214214D` | |
| LDM | Leader Super | (solo si es líder) | super exclusivo del líder |

## 4. Ejemplos por personaje (de muestra)

> Los inputs universales (§2) son iguales; aquí solo los specials/supers.
> Confirma con el movelist in-game (training → command list). Los marcados ⚠
> hay que verificar.

### Ash Crimson (0x00)
- Ventôse: `236A` / `236C` (proyectil)
- Floréal: `236B` / `236D` ⚠
- Nivôse: `214A` / `214C` ⚠
- **Super** Sans-Culottes: `236236A` / `236236C` → act 206 *(confirmado; IDs locales de Ash)*
- **Super** (kick): `236236B` / `236236D` → act 207 *(confirmado; IDs locales de Ash)*
- **Super** Germinal: `236236E` durante Sans-Culottes → act 208 *(confirmado; IDs locales de Ash)*

> Los action IDs son locales al UNI de cada personaje. No se debe asumir que
> el `action=206` de Gato es el `action=206` de Ash: en el dump actual Ash
> usa `anim154`/familia `0x8000`, mientras Gato usa `anim162`/familia `0x0034`.

### Oswald (0x01)
- Specials con cartas: `236A/C`, `214A/C`, `623A/C` ⚠ (combos de palos)
- **Super**: `236236A/C` ⚠

### Shen Woo (0x02)
- Gekiken (puño cargado): `236A` / `236C`
- Zetsushou (uppercut): `623A` / `623C` ⚠
- Tankuu: `214B` / `214D` ⚠
- **Super** Bakused: `236236A` / `236236C` ⚠

## 5. Modo de ejecución

### A) Manual (ahora, sin hardware)
Abre training, corre `capture_flycast_v3.py --frames 1500`, y ejecuta el guion
§2 (+ §4 del personaje) leyendo la tabla. Rápido para una primera cobertura.

### B) TAS driver (control USB / gamepad virtual) — el plan ideal
`scripts/tas_driver.py` (esqueleto listo) traduce la notación de este guion a
secuencias de gamepad con timing por frame y las envía a Flycast. Backends:
- **`vgamepad`** (recomendado, software): `pip install vgamepad` + ViGEmBus.
  Sin hardware. Flycast lee un Xbox360 virtual.
- **Arduino Leonardo** (HID gamepad por serial): el driver manda los estados
  por puerto serie; el firmware los reproduce como gamepad USB.

El orquestador recorre el guion (definido como datos), por cada move resetea a
neutral, envía el input, y marca el rango de frames en el NDJSON del capturador.

## 6. Sincronización con el capturador

El capturador (`capture_flycast_v3.py`) ya registra `actionID` por frame, así
que el cambio de `actionID` delimita cada move automáticamente. El orquestador
TAS puede además inyectar un marcador `move_label` en el NDJSON al iniciar cada
input, para etiquetado exacto (input intencionado → actionID resultante).
