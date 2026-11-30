# La ventana de cancelación de K': por qué es tan ancha (21-oct-2026)

> Pregunta del usuario: «sigue siendo un misterio por qué tiene tanta ventana de
> cancelación». Con el versus de K' desbloqueado por fin se puede medir en
> runtime, y la causa queda localizada en los datos del UNI.

## Respuesta corta

**K' cancela a super en todos los retardos medidos (0-28 frames)**, con la
misma ley que Kula. Lo que la hace «amplia» no es una clase especial ni un
mecanismo de cancelación oculto: es que **su caja de ataque dura 3 frames
seguidos (12 ticks) donde la mayoría del roster tiene 1 (2 ticks)**, y el motor
sólo permite cancelar mientras el frame actual tiene caja de ataque activa.

## 1. La medición en runtime

Con el versus desbloqueado (`[[clock]] rearm` + `[[flags]]`, ver
[`kprime-versus-desbloqueo-2026-10-20.md`](kprime-versus-desbloqueo-2026-10-20.md)),
`scripts/measure_cancel_window.py` ya corre sobre K':

```bash
python3 scripts/measure_cancel_window.py --character k-prime --normal 99 \
    --button y --delays 0,4,8,12,16,20,24,28 --hold-clock --duration 300
```

| retardo | 0 | 4 | 8 | 12 | 16 | 20 | 24 | 28 |
|---|---|---|---|---|---|---|---|---|
| K' crouch HK (99) | sí | sí | sí | sí | sí | sí | sí | sí |
| Kula crouch D (99) | sí | sí | sí | sí | sí | sí | sí | sí |

Y el **close HP** de K' (acción 94), que es el golpe con la ventana más
ancha, cancela también en **todos** los retardos medidos:

| retardo | 0 | 2 | 4 | 6 | 8 | 10 | 12 | 16 | 20 |
|---|---|---|---|---|---|---|---|---|---|
| K' close HP (94) | sí | sí | sí | sí | sí | sí | sí | sí | sí |

Las trayectorias son las de K': el normal 99 y después las acciones
206 → 208 → 216 (la cadena de super). En los retardos 24
y 28 se ve antes el paso por la agachada (acciones 5 y 6), que es el efecto
colateral de que la entrada del super empieza con «down» y **rompe la
agachada** del normal.

**Conclusión: la ventana de cancelación de K' no es más corta que la de
nadie, ni más larga: cancela siempre.** Lo que el usuario observaba como
«mucha ventana» es que **cancela tarde**, es decir, que el super todavía
entra cuando el normal ya está en recovery.

## 2. La causa: la caja de ataque de K' dura 3 frames

El motor marca en `state+0x18` el bit `0x80` mientras el frame actual tiene
caja de ataque activa, y la regla de cancelación usa ese bit. Con la
**categoría de caja del motor de Dreamcast** (ver §3), los frames con caja de
ataque activa por normal son:

| personaje | 88 | 89 | 90 | 91 | 92 | 93 | 94 | 95 | 96 | 97 | 98 | 99 |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| Ash | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 2 | 1 | 1 | 1 |
| Oswald | 1 | 1 | 1 | 1 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 4 |
| Shen Woo | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 2 | 1 | 3 | 1 |
| Ralf | 2 | 2 | 1 | 2 | 2 | 2 | 1 | 1 | 1 | 1 | 2 | 1 |
| **K'** | 1 | 1 | 1 | 1 | 1 | 1 | **3** | **3** | 2 | 1 | **3** | **3** |
| Kula | 2 | 2 | 1 | 1 | 3 | 2 | 2 | 3 | 1 | 2 | 3 | 1 |

K' tiene **3 frames** de caja de ataque en sus cuatro golpes pesados (94 close
HP, 95 HP lejos, 98 HK lejos, 99 crouch HK) y 1 en los ligeros. En el roster
completo, 22 personajes tienen 1 frame, 5 tienen 2, 2 tienen 3 (K' y Shion) y
1 tiene 4 (Oswald).

El detalle de por qué K' tiene 3 (close HP, animación 92):

```
seq 0 dur2  mask=0x0C  ataque=0     cajas: slot2=box1, slot3=box2   (cuerpo)
seq 1 dur2  mask=0x00  ataque=0     (hereda)
seq 2 dur1  mask=0x06  ataque=0
seq 3 dur4  mask=0x01  ataque=1     slot0=box33 (cat 8 = ATAQUE)
seq 4 dur4  mask=0x01  ataque=1     slot0=box33 (cat 8 = ATAQUE)
seq 5 dur4  mask=0x00  ataque=1     slot0=box33 (heredada)
seq 6 dur5  mask=0x00  ataque=0
```

K' **define** la caja de ataque en dos frames de 4 ticks y en el tercero sigue
**heredada**: 12 ticks de ventana. Ash, en cambio, la define en un frame de
2 ticks y en el siguiente la máscara activa ya no incluye el slot 0: 2 ticks.

En ticks, el contraste es:

| | close HP | HP lejos | crouch HK |
|---|--:|--:|--:|
| Ash | 2 | 2 | 4 |
| **K'** | **12** | **9** | **9** |
| Kula | 9 | 7 | 5 |

## 3. Corrección de la tabla de cajas: la del motor, no la de PS2

Para medir esto bien hubo que arreglar un bug del visor.

El ETL decidía qué caja es ofensiva con la tabla de **PlayStation 2**
(`BOXTYPES`, copiada de `lua/game/pcsx2/kof_xi/boxtypes.lua`), que **no es la
del motor de Dreamcast**. La del motor vive en RAM, en `0x8C12C114` (256
bytes, índice = `box_id`), y se lee de una captura real:

```bash
python3 -c "
d=open('artifacts/uni-decomp/ash-versus/f3-contact-entry-capture-2026-10-09/uni-probe/entry-8c0b4c86.ram','rb').read()
print(d[0x12C114:0x12C114+256].hex(' '))"
```

| `box_id` | tabla de PS2 (la que usaba el visor) | tabla del motor (DC) | efecto |
|---|---|---|---|
| 0x01-0x06 | `vulnerable` / `counterVuln` (tres tipos) | **categoría 1** (cuerpo) | el handler del atacante devuelve −1: **nunca** inicia contacto |
| 0x6E | `attack` | **categoría 7** | el handler también devuelve −1: **no puede golpear** |
| 0x20-0x60 | `attack` | categoría 8 | sí puede golpear |

**Medido:** con la etiqueta de PS2, **12.691 frames de 173.471** salían
marcados como ataque sin serlo, y **7.080 cajas** que el motor no puede usar
estaban etiquetadas como `attack`. Con la categoría del motor son **7.038**
frames con ataque.

La tabla del motor está ahora en `src/pal_uni_parser.py`
(`MOTOR_BOX_CATEGORY`, `motor_box_can_hit`) y el ETL la usa para
`attack_active`. La etiqueta *textual* se conserva (sirve para leer), pero ya
no decide nada.

## 4. Lo que NO es la causa (corregido)

La nota de ventanas de cancelación afirmaba que el byte de clase de contexto
«cambia por personaje» (0x0A en Ash, 0x0B en K', 0x0A en Kula) y que eso
explicaba la diferencia. **Era incorrecto.** Medido contra el UNI y contra una
captura de RAM del runtime:

- el byte crudo es **0x21 para todas las acciones 88-99 y para los 40
  personajes** (variantes 0-7; las variantes 8+ apuntan a otras tablas);
- la tabla global `0x8C111630` vale `00 10 20 30 40 50 60 10 10 00 10 10 00
  00 00 00`, así que el nibble 2 remapea a **clase 0x20**;
- la DB reconstruida lo confirma: las **480** acciones 88-99 de los 40
  personajes tienen `context_class = 32` (0x20) **sin una sola excepción**.

O sea: **la clase de contexto de los normales no diferencia a nadie**. La
diferencia de K' es puramente geométrica: su caja de ataque dura más.

## 5. Publicación del visor

El export estático de la webapp está en `dist/` con la versión **0.4.0**
(que lleva estas correcciones). La publicación a Cloudflare **no** se pudo
hacer en esta sesión: el token de OAuth guardado en
`~/.config/.wrangler/config/default.toml` ha expirado y no se refresca en un
entorno no interactivo, y `wrangler` pide `CLOUDFLARE_API_TOKEN` o
`wrangler login` en una terminal interactiva.

```bash
npx wrangler login        # en una terminal interactiva
make export-viewer && npx wrangler deploy
```

## 6. Lo que queda por medir

- Sigue pendiente el `blockstun` / `block_damage`: la rama guardada (modo 1,
  `0x8C0A5464`, campo `0x02`) no tiene ninguna captura de bloqueo con
  contacto real.
- Y el `nibble 5` de los extras de Sec10, el único sin semántica (4.871
  registros en 40 personajes).
