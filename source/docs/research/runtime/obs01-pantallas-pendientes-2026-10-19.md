# OBS-01 · Pantallas que faltaban en F1 (19 de octubre de 2026)

Cierra el apartado «Pendiente» de
[f1-pantallas-render-headless-2026-10-18.md](f1-pantallas-render-headless-2026-10-18.md)
§6 y la fila OBS-01 del
[plan de validación](../../plans/plan-validacion-original-y-recuperacion.md). Base
`61cccff`. Se usó la misma receta sin ventana de F1 (`--dump-ta` +
`kofxi_render_capture` con Lavapipe) y los `inputs.csv` que ya estaban en el
repositorio; no hubo que recompilar nada.

## 1. Resultado

| Word | Dec | Pantalla observada | Captura | Corrida / frame |
|---|---|---|---|---|
| `0x0300` | 768 | `INSERT COIN(S)` / `CREDITS 0` (atractivo) | `0300-insert-coin.png` | `obs01-boot300-158` / 158 |
| `0x0005` | 5 | Transición **negra** (un polígono, sin textura) | `0005-negro-transicion.png` | `obs01-final5` / 10660 |
| `0x0201` | 513 | Atractivo de arranque: logo *THE KING OF FIGHTERS XI* + `© SNK PLAYMORE` | `0201-atract-logo-vs.png` | `obs01-match-return` / pelea 900 |

Capturas en `docs/research/images/obs01-2026-10-19/`.

- **`0x0300`** es la pantalla de atractivo con `INSERT COIN(S)` arriba y
  `CREDITS 0` abajo. En el arranque vive en 101–162 (el `0x0301` de selección
  entra en 163), es decir, entre el copyright y la selección de personaje.
- **`0x0005`** no es una pantalla: dura dos frames (10660–10661) y el
  rasterizador recibe **un solo polígono sin textura**, negro absoluto. Es el
  enlace vacío por el que el juego sale del `GAME OVER` hacia el arranque. Esto
  respalda la lectura de F1 («no es una pantalla final propia»): el word
  `328193 = (0x0005 << 16) | 0x0201` describe el **paso** `0x0005`→`0x0201`, no
  una pantalla de final.
- **`0x0201`** vuelve a ser la cabecera de atractivo (logo + copyright),
  capturada esta vez desde la ruta de timeout de versus, no desde el arranque.
  La captura de F1 (`boot70`) pilló el mismo word en el tramo en que solo se ve
  `© SNK PLAYMORE`; a los 900 frames de pelea el logo ya está dibujado, con el
  mismo `CREDITS 1`. Es la misma pantalla en otro momento de su animación.

## 2. La ruta de timeout de versus llega al atractivo, no a Player Select

`recomp/scenarios/f4-ai-match-return.toml` (reloj a cero en el 60, `A` en
730/820, `start` en 910, `A` en 1200) con el binario actual reproduce la cadena
de [f5-final-screens](f5-final-screens-2026-10-11.md) §2 y añade el nombre
visual que allí faltaba:

| frame absoluto | pelea | escena | lectura |
|---:|---:|---|---|
| 6681 | 724 | `0x0201` (`328193`) | atractivo de arranque (logo + copyright) |
| 6874 | 917 | `0x0300` (`33620736`) | `INSERT COIN(S)` — con el `start` del 910 |
| 7175 | 1218 | `0x0301` (`50332417`) | selección de personaje — con el `A` del 1200 |

`origin` (declaración `ready`) = 5957, así que la captura pedida en el escenario
(pelea 900 → frame absoluto 6857) cae dentro de `0x0201` y es la imagen de la
tabla §1.

Conclusión: al cerrarse el combate por tiempo el motor **no** vuelve a un menú
interactivo de resultado. Reproduce el mismo arranque que el boot
(`0x0201` → `0x0300` → `0x0301`) y avanza con las pulsaciones de confirmación.
Esto resuelve el segundo pendiente de F1 §6 y confirma la nota de
[f5-final-screens](f5-final-screens-2026-10-11.md) §3: `0x0201` **no** identifica
Player Select. El comentario del escenario, que aún decía «Player Select», se
corrigió.

## 3. Límites

- Es un snapshot del TA + VRAM de **un** frame por corrida; sirve para
  **nombrar** pantallas, no para acreditar equivalencia de hardware (sigue el
  límite de F1 §2).
- La captura de `0x0005` es negra porque la pantalla lo es; no se distingue de un
  fallo de captura más que por el recuento del rasterizador (1 polígono, 0
  texturas) y por las dos transiciones vecinas.
- No se toca el detalle de *gameplay* de las clases de `b2b` (F3).
