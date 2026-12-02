# Lanzador en ventana: captura con overlay y persistencia (6-nov-2026)

## Qué se verificó

1. La ventana presenta el **lanzador** antes de ejecutar el guest.
2. La captura incluye el **overlay** (la tarjeta y el contador de FPS), no solo
   los píxeles del juego.
3. Los valores de `settings.txt` se leen al arrancar: modo, equipos, escala,
   filtro, presentación y FPS.

## Cómo se captura

La captura por defecto (`--screenshot-at`) lee los píxeles **del juego**, sin
overlays; por eso salía gris con el lanzador abierto. La opción
`--screenshot-presented` lee la imagen presentada por la ventana:

```sh
kofxi_boot --config recomp/games/kofxi/kofxi.toml --launch-menu --window \
  --no-audio --settings <dir>/settings2.txt \
  --screenshot-presented --screenshot-at 10
```

La captura se escribe con el frame presentado 10 y el guest aún en 0 (el
lanzador bloquea el arranque), que es justo lo que se quiere comprobar.

## Evidencia

`artifacts/modes-perf/20261106-launcher/launcher-settings2.png`:

- MODE **TRAINING**
- P1 **ELISABETH / DUO LON / BENIMARU**
- P2 **RYO / DUCK KING / KIM**
- SCALE **3X**, FILTER **SMOOTH**, PRESENT **IMMEDIATE**, FPS **ON**

Todos esos valores vienen de `settings2.txt`, no de los defaults. El contador de
FPS también aparece en la misma captura, lo que confirma que el overlay se
compone y se captura.

`launcher-relative.png` repite la captura con ruta relativa de settings y da el
mismo resultado.

## Navegación y guardado (guion automatizado)

Para no depender de una pulsación física se añadió `KOFXI_MENU_SCRIPT`, un guion
de pasos sobre el lanzador (`down@2,right@3,...`), aplicado al menú real. Con:

```
KOFXI_MENU_SCRIPT="down@2,right@3,down@4,right@5,up@6,up@7,enter@10"
```

se obtuvo:

```
settings saved to artifacts/modes-perf/20261106-launcher-nav/settings.txt
launch: effective mode versus (settings)
```

y el archivo guardado contiene:

```
mode=versus
char0=3
char1=1
char2=2
char3=7
char4=6
char5=9
```

Es decir: bajar a MODE, cambiar a VERSUS, bajar a P1 A, cambiar el personaje,
volver a START y pulsar ENTER inicia el modo elegido **y guarda los cambios**.
La captura del lanzador con esos valores está en `launcher-settings2.png`.

## Navegación física

No se ha automatizado la pulsación física en ventana. La lógica de navegación
(mover, ajustar, iniciar explícito, evitar personajes duplicados) está cubierta
por `kofxi.system_menu`, pero **no sustituye** una prueba manual con teclado o
mando. Queda pendiente:

- abrir con F2/P y recorrer filas con flechas,
- cambiar modo/equipos y comprobar que se guardan al cerrar,
- pulsar ENTER y comprobar que arranca el modo elegido.

## Límites

- La captura es de un backend (MoltenVK) y una resolución (640×480).
- No se probó redimensionado de ventana ni escala 2×/3× en el lanzador.
- No se verificó el guardado al salir por el menú (solo la lectura).
- El FPS mostrado es 0.0 porque el guest no ha arrancado.
