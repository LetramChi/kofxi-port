# Plan: publicar el visor en Cloudflare como sitio 100 % estático

> **Estado: ✅ IMPLEMENTADO** — `export_static.py` + adaptador `ds.js` (visor
> **y** playground) + `wrangler.jsonc` + `make export-viewer / publish-viewer`.
> `dist/` generado: 205 archivos, 75.5 MiB. Solo falta correr
> `npx wrangler login && npx wrangler deploy` (requiere tu cuenta).

**Veredicto: sí es posible, y bien.** El visor solo *lee* — nada de lo que hace
necesita servidor. Todo el contenido de la API se puede pre-exportar a JSON +
atlas PNG en un `dist/` de **~60–70 MB y ~130 archivos**, muy dentro de los
límites de Cloudflare (20 000 archivos, 25 MiB por archivo, hosting estático
gratis). Bonus: el **playground también califica**, porque su colisión ya
corre en JavaScript (`detectHits()`), no usa `/api/sim/hits`.

---

## 1. Números medidos (contra `data/kofxi.db`)

| Qué | Medido | Implicación para el export |
|---|---|---|
| Sprites horneados | **20 454 PNGs**, 58.3 MB, promedio 2.8 KB | ❌ como archivos sueltos rozan el límite de 20 000 → **atlas por personaje** |
| Área de sprites por personaje | máx 8.7 Mpx (char 38) | ✅ cabe en UN atlas 4096×4096 (16.7 Mpx) por personaje |
| PNG por personaje | máx ~2.1 MB | ✅ atlas muy bajo el límite de 25 MiB |
| Datos relacionales | 20 688 anims · 133 731 frames · 49 066 hitboxes · 23 010 acciones | ~1 MB de JSON crudo por personaje (~200–300 KB con brotli, que Cloudflare aplica solo) |
| `uni_blob`/`pal_blob` | 62 MB | **no se exportan** — son la fuente del ETL, el visor no los toca |
| Paletas horneadas | **solo `palette_index = 0`** | el visor estático parte con 1 paleta (ver §6) |

Presupuesto final estimado: 40 atlas (~50–58 MB) + ~80 JSON (~40 MB crudos,
~8 MB en el cable) + HTML. Total ≈ **65 MB, ~130 archivos**.

## 2. Arquitectura del export

Nuevo módulo `webapp/kofxi_web/etl/export_static.py` (hermano de `build_db.py`,
lee la DB, no la ROM):

```
dist/
├── index.html                     ← anims.html adaptado (§4)
├── playground.html                ← opcional, fase 2
├── data/
│   ├── characters.json            ← lo que hoy da GET /api/characters
│   └── {cid}/
│       ├── actions.json           ← GET /api/characters/{cid}/actions
│       ├── animations.json        ← GET /api/characters/{cid}/animations
│       └── frames.json            ← TODAS las anims del personaje en un archivo
│                                     { "157": [ {frame…, hitboxes:[…]}, … ], … }
└── sprites/
    └── {cid}/
        ├── atlas0.png             ← todos los TD usados, paleta 0
        └── atlas0.json            ← { "512": {x,y,w,h}, … }  (td → rect)
```

Decisiones y porqués:

- **`frames.json` único por personaje** en vez de uno por animación: 40 × ~500
  animaciones = 20 000 archivos (mata el límite él solo). Un archivo por
  personaje (~1 MB crudo, ~250 KB brotli) se carga una vez al elegir personaje
  y además elimina los ~500 fetches secuenciales que hoy hace el visor — el
  cambio de personaje quedará *más rápido* que contra FastAPI local.
- **Atlas por personaje** con shelf-packing simple (Pillow: ordenar por alto,
  filas). Con 8.7 Mpx máximos no hace falta nada sofisticado; un solo PNG
  indexado por personaje.
- El export es **derivado y desechable**, igual que la DB: `dist/` va al
  `.gitignore`.

## 3. Límites de Cloudflare que aplican (verificar con `wrangler` al implementar)

| Límite | Valor | Nosotros |
|---|---|---|
| Archivos por deploy (Workers static assets / Pages) | 20 000 | ~130 ✅ |
| Tamaño por archivo | 25 MiB | máx ~2.5 MB ✅ |
| Requests / ancho de banda de estáticos | gratis, ilimitado | ✅ |
| Compresión brotli/gzip de JSON | automática | JSON viaja ~4× más chico ✅ |

Recomendación: **Workers con static assets** (la vía que Cloudflare recomienda
hoy por sobre Pages) con un `wrangler.jsonc` mínimo sin código de worker:
solo `assets = { directory = "dist" }`. Cero JavaScript de servidor.

## 4. Cambios al frontend (lo único con diff real)

`anims.html` hoy llama 5 endpoints vía `jget()`. Se introduce un **adaptador
de datos** de ~40 líneas para que la misma página funcione en ambos modos:

```js
const DS = STATIC_MODE ? {
  characters: () => jget("data/characters.json"),
  actions:    cid => jget(`data/${cid}/actions.json`),
  animations: cid => jget(`data/${cid}/animations.json`),
  frames:     async (cid, anim) => (await charFrames(cid))[anim] ?? [],  // cacheado
  spriteDraw: …                                                          // desde atlas
} : { /* modo API actual, sin cambios */ };
```

Puntos concretos:

1. `loadAnim()` (línea ~170): cambia `jget(/api/…/frames)` por `DS.frames()`.
2. **Sprites**: el cambio más visible. Hoy: `new Image()` por TD con
   `img.src = /api/sprites/…`. Estático: una sola `Image` (el atlas) y en
   `show()` reemplazar `ctx.drawImage(img, x, y, w, h)` por la forma de 9
   argumentos `ctx.drawImage(atlas, sx, sy, sw, sh, x, y, w, h)` con el rect
   de `atlas0.json`. Son 2 sitios de dibujo (visor) + 1 (playground).
3. El selector de paleta se puebla con las paletas disponibles en el export
   (por ahora `[0]`) en vez de `0–31` libre.
4. `STATIC_MODE` se decide solo: `const STATIC_MODE = !location.pathname` …
   mejor explícito: el export escribe `window.STATIC_MODE = true` en una
   línea al copiar el HTML, y el archivo de `webapp/static/` queda como está
   (una sola fuente, dos destinos).

El playground usa exactamente los mismos 3 endpoints + sprites → el mismo
adaptador lo deja publicable gratis (fase 2).

## 5. Deploy

```bash
#一 vez:
npm i -g wrangler && wrangler login

# cada publicación:
python -m kofxi_web.etl.export_static          # DB → dist/  (~10 s)
wrangler deploy                                # → https://kofxi-viewer.<subdominio>.workers.dev
```

`wrangler.jsonc` (en `webapp/` o raíz):

```jsonc
{
  "name": "kofxi-viewer",
  "compatibility_date": "2026-07-01",
  "assets": { "directory": "../dist", "not_found_handling": "404-page" }
}
```

Y un target `make publish-viewer` que encadene export + deploy.

**Nota de contenido**: los sprites son material del juego. En un
`workers.dev` privado/no listado es bajo perfil, pero es tu decisión
publicarlo abierto o ponerle Cloudflare Access (gratis hasta 50 usuarios).

## 6. Qué queda fuera (y su camino si algún día lo quieres)

- **Paletas ≠ 0**: hoy la DB solo tiene la 0 horneada. Opción barata: hornear
  2–3 paletas al exportar (`build_db --pal`) → +50 MB por paleta extra.
  Opción elegante (futuro): exportar sprites indexados + las paletas crudas
  (`pal_blob` = 0.2 MB) y recolorear en canvas — paletas infinitas casi
  gratis, pero es trabajo de shader/ImageData.
- **`POST /api/sim/hits`**: no lo usa ningún frontend; no se pierde nada.
- **SQLite en el navegador** (sql.js + range requests sobre una DB slim):
  descartado como vía principal — más complejo, peor cache, y el "juego en
  SQL" ya lo tienes en local. Anotado solo como curiosidad.

## 7. Fases y costo

| Fase | Trabajo | Costo |
|---|---|---|
| 1. `export_static.py` (JSON + atlas + copia de HTML) | script ~150 líneas, Pillow shelf-packing | el grueso |
| 2. Adaptador `DS` + drawImage de atlas en `anims.html` | ~60 líneas JS | chico |
| 3. `wrangler.jsonc` + `make publish-viewer` + `.gitignore dist/` | config | trivial |
| 4. (opcional) playground estático | reusar adaptador | chico |

Prerrequisito recomendado: aplicar antes el fix del factor 2
([plan_playground_alineacion_cajas.md](plan_playground_alineacion_cajas.md))
para no publicar cajas infladas.

## 8. Verificación

1. `python -m http.server -d dist` → el visor debe funcionar idéntico al modo
   API (mismo personaje/acción lado a lado).
2. Chequeo de presupuesto en el export: el script imprime nº de archivos y
   bytes totales, y **falla** si algún archivo supera 24 MiB o el total de
   archivos supera 19 000 (margen de seguridad).
3. Post-deploy: abrir 3 personajes, verificar frame data y hitboxes contra el
   visor local; mirar en DevTools que los JSON llegan con `content-encoding:
   br` y los atlas cacheados con ETag.
