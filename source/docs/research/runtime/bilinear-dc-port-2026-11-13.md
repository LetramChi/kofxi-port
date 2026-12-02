# Bilinear del port de Dreamcast: los tres parches del TXT (13-nov-2026)

**Pregunta:** el GDI de Dreamcast que subió el usuario trae un TXT que parchea
tres offsets de `track04.iso` para desactivar el filtrado. ¿Cuál de ellos apaga
el bilinear, por qué la aplicación anterior produjo bugs raros (cancelaciones y
gasto de skill), y se puede hacer mejor en `dream-recomp`?

**Respuesta corta:** los tres offsets son reales y apagan el **TSP FilterMode**
(bits 13-14) en tres sitios coherentes; el TXT no toca la lógica de juego. Los
bugs no vienen de esos bits: vienen de (a) aplicar las **direcciones guest del
port** en el recomp, que carga el payload 0x100 bytes más abajo, o (b) el mod
"bilinear" de la comunidad de Atomiswave, que anula funciones de gameplay. La
vía segura en el recomp es forzar point sampling **en el sampler del host**, sin
tocar el estado del guest: `recomp/patches/0075-textures-point-sampling.patch`.

## 1. De dónde sale `track04.iso`

El GDI tiene dos pistas de datos:

| Pista | LBA | Archivo | Qué es |
|---|---:|---|---|
| 3 | 45000 | `track03.iso` | ISO9660 con `0GDTEX.PVR` y la entrada de `1ST_READ.BIN` |
| 4 | 450000 | `track04.iso` | `1ST_READ.BIN` del port (582 sectores; 1.189.920 B útiles) |

La entrada de directorio de `track03.iso` declara
`1ST_READ.BIN;1 extent=450000 size=1189920`, justo el LBA de `track04`.
`track04.iso` empieza con el bootstrap estándar de Dreamcast
(`02 d2 02 93 32 22 03 a0 …`), que en `fmem1` está en el offset **0x100**.
`track04.iso` omite la cabecera de 0x100 bytes del ROM de Atomiswave, por lo que
el offset 0 de la pista corresponde al payload cargado en `0x8C010000`.

El payload que usa el recomp es el original:

```
recomp/games/kofxi/extracted/kofxi_payload.bin
  = decrypted/ax3201p01.fmem1.dec[0x100 : 0x100+0x122820]
  tamaño 1189920  sha256 fba042d3…
```

`track04.iso[:1189920]` **no** es idéntico al payload: difiere en **1.183
bytes**. El port chino no es solo el ROM original con tres `nop`; también trae
stubs/cambios propios de hardware y el desbloqueo AllFighters (por ejemplo
`track04[0x5665A] = 0xFF`, que en el recomp corresponde a `0x8C06665A`). Aun así,
las funciones de los tres sitios son las mismas: en una ventana de ±32 bytes
alrededor de cada offset, **solo cambian los dos bytes parcheados**. Eso permite
usar el port como referencia de los tres bits de filtrado, no del resto del
gameplay.

## 2. Los tres sitios, uno a uno

La dirección del recomp y la dirección guest del port Dreamcast se obtienen
sumando el offset de `track04.iso` a `0x8C010000`. El archivo es el payload de
`fmem1` a partir de su offset `0x100`, no una imagen que conserve esos primeros
0x100 bytes.

| Offset TXT | Original | Parche | Función / sitio | Efecto del `nop` |
|---:|---|---|---|---|
| `0x000522` | `4b 20` = `or r4,r0` | `09 00` | `fn_8c010516`, setter global de TSP | deja FilterMode en 0 (point) |
| `0x00A9084` | `1b 20` = `or r1,r0` | `09 00` | `fn_8c0b8f4e`, rama de `0x8C0B907A` | no pone el bit 13 (`0x2000`) de `ctx+0x494` |
| `0x00A9108` | `2b 21` = `or r2,r1` | `09 00` | `fn_8c0b8f4e`, rama de `0x8C0B90FE` | no pone el bit 14 (`0x4000`) de `ctx+0x494` |

### Sitio A — setter global del TSP (`fn_8c010516`)

En el recomp, `0x8C010516` es:

```
r5 = 0x8C13D7CC            ; puntero a un objeto global
r1 = 0xFFFF9FFF            ; máscara: limpia los bits 13-14
r3 = *(u32*)r5
r0 = *(u32*)(r3 + 8)
r0 &= r1
r0 |= r4                   ; modo de filtro pedido
*(u32*)(r3 + 8) = r0
rts
```

El `and` limpia exactamente los bits 13-14 y el `or` mete el modo que pide el
llamador. Al sustituir el `or` por `nop`, el campo queda en `field & 0xFFFF9FFF`:
**FilterMode 0 (point)**. Es el sitio global, el que más se parece a un
"desactivar bilinear" de libro.

### Sitios B y C — TSP por contexto (`fn_8c0b8f4e`)

`fn_8c0b8f4e` (rango guest `0x8C0B8F4E..0x8C0B91AA`) construye el estado de
render de un contexto. En `0x8C0B907A`:

```
if (*(u32*)(r15 + 176) == 0) {
    r0 = *(u32*)(ctx + 1172);   // 0x494
    r0 |= 0x2000;               // bit 13
    *(u32*)(ctx + 1172) = r0;
    *(u8*)(ctx + 1265) = 2;     // 0x4F1
}
```

En `0x8C0B90FE`:

```
r1 = *(u32*)(ctx + 1172);       // 0x494
r1 |= 0x4000;                   // bit 14
*(u32*)(ctx + 1172) = r1;
```

El campo `ctx+0x494` es una palabra TSP de los sprites. Los bits 13-14 son el
**FilterMode** del hardware, tal como los define
`third_party/dream-recomp/render/include/dream/render/tsp.h` y fija
`render/tests/test_tsp.cpp` contra Flycast: `tsp_filter_mode(w) = (w >> 13) & 3`.
El sitio B pone el bit de bilinear sólo en una rama; el C añade el otro bit. Al
quitar los dos `or`, el modo queda en 0. No hay aquí ninguna escritura a
input, cancelaciones, medidor ni contadores de skill.

### Por qué los tres juntos

Los tres apuntan al mismo campo de hardware desde dos rutas: el setter global
(A) y el TSP por contexto (B/C). Un parche que sólo aplique uno puede dejar el
otro camino con filtrado; el TXT aplica los tres. La comprobación de la copia
subida da `09 00` en los tres, así que **el GDI ya viene parcheado**.

## 3. El bug de las cancelaciones y del skill

Hay dos causas distintas y ambas explican los síntomas sin culpar al filtrado:

1. **Direcciones del port usadas en el recomp.** El TXT da direcciones guest del
   port (`0x8C010622`, `0x8C0B9184`, `0x8C0B9208`). El recomp carga el mismo
   fichero en `0x8C010000`, no en `0x8C010100`. Si se escriben esos `nop` en las
   direcciones del port dentro del recomp, se cae en otras instrucciones:
   - `0x8C010622` → `mov.l r0,@(8,r6)` (store del accessor **siguiente**);
   - `0x8C0B9184` → `add #4,r15` (restauración de pila; un `nop` rompe el
     retorno del frame);
   - `0x8C0B9208` → `mov.l r3,@(r0,r1)` (store dentro de un bucle; un `nop`
     salta la escritura).

    **Corrección de mapeo (15-nov-2026):** los offsets del TXT son offsets de
    `track04.iso`; como la pista corresponde a `fmem1[0x100:]` pero el segmento
    de `fmem1` se carga en `0x8C010000`, el guest del port también se obtiene
    sumando a `0x8C010000`. Por tanto, los guest correctos del port son
    **`0x8C010522`**, **`0x8C0B9084`** y **`0x8C0B9108`**, iguales a los offsets
    de guest del recomp para estos sitios. Se retira la afirmación previa de
    que las direcciones `+0x100` del port caían en instrucciones ajenas; no
    sustenta los bugs de cancelación/skill. La causa del mod comunitario
    separado descrita en el punto 2 no cambia.

2. **El mod "bilinear" de la comunidad de Atomiswave.** El informe
   [`rom-mod-incident-2026-11-05.md`](rom-mod-incident-2026-11-05.md) documenta
   que ese zip anula dos funciones y fuerza una constante:
   `0x8C07C854` (la puerta de **L CMD FREE**), `0x8C07EE94` y `0x8C08109C`.
   `L CMD FREE` es justamente la bandera que controla los comandos/LDM; anular
   la función explica "no me dejaba cancelar normales a command normals" y el
   gasto de skill. Ese mod **no** es el TXT del port de Dreamcast.

El parche de los tres bits TSP no toca ninguna de esas rutas. Aun así, para
eliminar todo riesgo, la propuesta del recomp no parchea el guest.

## 4. Parche en `dream-recomp`: override en el sampler

`recomp/patches/0075-textures-point-sampling.patch` añade una opción **opt-in**
que fuerza point sampling en el `TextureCache` del host:

- `TextureCache::set_force_point_sampling(bool)`; el flag entra en la clave del
  sampler (bit 0x80), así que se puede cambiar en caliente sin reutilizar el
  sampler del otro modo.
- `bilinear = !force_point_sampling_ && tsp_filter_mode(tsp) != 0`.
- `SystemSettings::bilinear = true` por defecto; fila `TEXTURES` en SYSTEM
  (`< BILINEAR >` / `< POINT >`), clave `textures=point|bilinear` en
  `settings.txt` y variables `KOFXI_TEXTURES=point|bilinear` /
  `KOFXI_POINT_TEXTURES=1` para una corrida.
- `boot_main` aplica el ajuste al crear la ventana y cuando el menú cambia.
- `kofxi_texture_cache_tests` comprueba que un TSP con bilinear construye un
  sampler point cuando el override está activo (`forced_point_samplers`).

Por qué es más seguro: el estado del guest queda **exactamente** como el
original. La palabra TSP sigue diciendo bilinear; el renderer decide ignorarla.
No hay ningún `nop` en el binario traducido, así que no se puede romper una
cancelación, un command normal, el medidor ni el input.

### Cómo probarlo

```
# menú: F2 → SYSTEM → TEXTURES < POINT >
# o una corrida concreta:
KOFXI_TEXTURES=point ./build/recomp/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml --window

# o persistente en settings.txt:
textures=point
```

Para el experimento **guest-code** (el equivalente exacto al port), el mismo
fichero se puede parchear en los offsets del TXT, que **son los mismos offsets
del payload**, y regenerar el código:

```
python3 recomp/scripts/verify_bilinear_sites.py
python3 recomp/scripts/verify_bilinear_sites.py --write-out /tmp/kofxi_nobilinear.bin
python3 recomp/scripts/verify_bilinear_sites.py "King of Fighters XI GDI/track04.iso" \
    --restore /tmp/track04_original_filter.iso
```

El script imprime la dirección correcta del recomp y la del port, y avisa del
desfase de 0x100. `--write-out` parchea una copia del payload y `--restore`
devuelve una copia de `track04` a los tres bytes originales para comparar el
port; no modifica el GDI ni el payload.

## 5. ¿`fs_extracted` en vez de los ROMs directos?

Para el **port de Dreamcast**, no parece una mejora. `track03.iso` es
prácticamente el layout de ROMs de Atomiswave:

| Offset en `track03.iso` | Contenido |
|---:|---|
| `0x000000` | IP.BIN / ISO9660 |
| `0x00A800` | `0GDTEX.PVR` (131.104 B) |
| `0x096000` | `mrom1` (32 MiB) |
| `0x2096000` | `mrom2` |
| `0x4096000` | `mrom3` |
| `0x6096000` | `mrom4` |
| `0x8096000` | `mrom5` |
| `0xA096000` | `mrom6` |
| `0xC096000` | `mrom7` |
| `0xE096000` | final de `mrom7` (más 0x4000 de cola) |

Las siete ventanas de 32 MiB coinciden **byte a byte** con
`decrypted/ax320?m01.mrom?.dec` (SHA-256 verificado). El puerto lee ventanas de
32 MiB en el orden que espera el juego. `fs_extracted/`
son 227 MiB de ficheros `NNNN_XXXX.UNI/PAL` (miles de ficheros, sin la ventana
lineal de 32 MiB). Usarlos en GD-ROM obligaría a un sistema de ficheros, a
muchos seeks y a reconstruir/relocalizar las ventanas de ROM; no hay evidencia
de que reduzca tiempos de carga, y complica el loader. `fs_extracted` es útil
para inspeccionar recursos y para el decomp, no como sustituto del layout de
ROMs en el puerto. En el recomp se usan los `.dec` originales por fidelidad; el
`fs_extracted` no participa en el runtime.

## 6. Verificación de esta pasada

| Comprobación | Resultado |
|---|---|
| El parche 0075 aplica tras 0074 sobre un staging limpio | OK; los 5 ficheros quedan idénticos al árbol modificado |
| Build headless Linux (gcc 12.2, sin SDL3) | `kofxi_boot` y `kofxi_devices_tests` compilan |
| `kofxi_devices_tests` | 76/76 casos, 918.215 aserciones, 0 fallos |
| Boot headless 600 frames | 0 llamadas sin traducir, 0 accesos sin mapear |
| `input_menu.cpp`, `texture_cache.cpp`, `test_texture_cache.cpp` | `-fsyntax-only` OK con cabeceras Vulkan |
| `verify_bilinear_sites.py` sobre el payload | tres sitios originales; direcciones del recomp correctas |
| `verify_bilinear_sites.py` sobre `track04.iso` | tres sitios ya en `nop`; build del port |

**Límites:** en este entorno no hay SDL3/glslc para compilar el backend Vulkan
de ventana, así que no se pudo ejecutar el A/B visual ni `kofxi.texture_cache`.
La compilación del sampler es sintáctica; la comprobación visual y de gameplay
queda pendiente. Esta nota no acepta gameplay ni cierra fases del plan maestro;
es una mejora opt-in del host.

## 7. Recomendación

1. Probar primero `TEXTURES < POINT >` (o `KOFXI_TEXTURES=point`). No toca el
   guest y no puede reproducir los bugs de cancelación/skill.
2. Si se quiere comparar con el port de Dreamcast, parchear el **payload** en
   `0x522`, `0xa9084`, `0xa9108` y regenerar; nunca escribir las direcciones
   guest del TXT en el recomp.
3. No volver a usar el zip "bilinear" de la comunidad: su mod anula funciones
   de gameplay, como ya quedó documentado en el incidente del 5-nov.

## Referencias

- `King of Fighters XI GDI/instrucciones.txt`, `readme.txt`, `track03.iso`,
  `track04.iso`.
- `recomp/games/kofxi/extracted/kofxi_payload.bin` y
  `decrypted/ax3201p01.fmem1.dec`.
- `recomp/patches/0075-textures-point-sampling.patch`.
- `recomp/scripts/verify_bilinear_sites.py`.
- `third_party/dream-recomp/render/include/dream/render/tsp.h` y
  `render/tests/test_tsp.cpp` (bits 13-14 = FilterMode).
- [`rom-mod-incident-2026-11-05.md`](rom-mod-incident-2026-11-05.md).
