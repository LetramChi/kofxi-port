# TIME RELEASE: el gate real es un page_index de 1 byte, no un contador de items

Fecha: 2026-11-09. Metodología: MAME `-debug` en vivo (watchpoints + `save`/`load`
de RAM para diff manual), romset propio verificado CRC32 contra
`src/kofxi_tool.py`. Todo lo de abajo está confirmado por ejecución real, no
son suposiciones estáticas.

## Resumen

El menú TIME RELEASE SETTINGS no está bloqueado por un contador de items que
excluya la entrada (como asumía `docs/guides/exe-editor.md` y
`docs/architecture/executable/analysis.md` §7). Está bloqueado porque **el
botón ">NEXT PAGE" de cada página de GAME SETTINGS tiene su destino
hardcodeado como instrucción `mov #N,Rn`**, sin ningún contador/límite
consultado en runtime:

- Page 1 → ">NEXT PAGE" escribe **1** en el selector de página.
- Page 2 → ">NEXT PAGE" escribe **0** en el selector de página (vuelve a Page 1).

No hay "cuántas páginas hay" en ningún lado: cada página define su propio
destino fijo. El renderer que consume el selector de página sí soporta más
valores — simplemente nada en el flujo normal de navegación los alcanza nunca.

## Direcciones confirmadas en runtime (corrige la doc anterior)

| Dirección SH-4 (RAM) | Qué es | Cómo se confirmó |
|---|---|---|
| `0x8C189128` | **Selector de página** (1 byte). `0`=GS Page1, `1`=GS Page2, `2`=BUTTON SETTINGS, `3`=**TIME RELEASE SETTINGS** | `save`/`load` diff antes/después de pulsar NEXT PAGE+Test; watchpoint confirma el PC exacto que escribe cada valor |
| `0x8C18926C` | Cursor del item dentro de la página actual (incrementa 1 por paso, no tiene wrap/clamp propio — el wrap lo hace el renderer vía módulo) | `save`/`load` diff en dos pasos consecutivos de cursor (3→4 confirmado) |

**Corrección importante**: `docs/architecture/executable/disassembly.md:453`
decía que `0x8C189129` era el "ítem seleccionado/cursor". Esa dirección (un
byte después del selector de página real) existe y se usa, pero **no se
escribe con la navegación normal** (confirmado con watchpoint de 1 byte,
F2 repetido, cero escrituras) — es el destino de un *reset* del cursor que
sólo ocurre al cambiar de página (ver abajo), no el cursor en sí. La
dirección real del cursor vivo es `0x8C18926C`, en una zona de memoria
completamente distinta. La vieja doc estaba adivinando a partir de
disassembly estático sin verificar en vivo.

## El código exacto (Page 2 → NEXT PAGE)

```
8C05C13C: mov #0,r2          ; <- byte parcheable: 00 -> 03
8C05C13E: mov.l [[email protected]_index],r1
8C05C140: mov.b r2,@r1       ; page_index = 0 (vuelve a Page 1)
8C05C142: mov #0,r0
8C05C144: mov.l [ptr@item_cursor],r2
8C05C146: mov.b r0,@r2       ; item_cursor = 0 (reset cursor para la nueva página)
8C05C148: bra 0x8c05c25e
```

El equivalente en Page 1 (confirmado primero, sirvió de referencia) está en
`0x8C05BF66` (`mov #1,r2`), extremo opuesto del mismo par ping-pong.

## El patch (un solo byte, confirmado también en el ROM encriptado)

| | Valor |
|---|---|
| Archivo | `ax3201p01.fmem1` decriptado (`decrypted/ax3201p01.fmem1.dec`) |
| Offset de archivo | `0x4C23C` |
| Byte original | `0x00` |
| Byte parcheado | `0x03` |
| Efecto | `mov #0,r2` → `mov #3,r2`: NEXT PAGE desde Page 2 salta directo a TIME RELEASE en vez de volver a Page 1 |

Verificado con round-trip completo: `decrypt(encrypt(parcheado)) == parcheado`
byte a byte (SHA-256 idéntico), usando `src/main.py encrypt` /
`src/kofxi_tool.py`.

### El cifrado de Atomiswave es sustitución pura por posición — el parche funciona directo sobre el archivo .fmem1 ENCRIPTADO, sin herramientas

Comparando el `.fmem1` encriptado original contra el re-encriptado desde el
`.dec` parcheado: **difieren en exactamente 1 byte**, en el mismo offset de
archivo:

```
offset 0x4C23C: 0x53 -> 0xD3
```

Esto confirma que el cifrado de Atomiswave (`AWCrypto`, clave `0xd3`) no tiene
ningún encadenamiento entre bytes vecinos — cada posición se cifra de forma
independiente. Consecuencia práctica: **no hace falta desencriptar nada para
aplicar este patch**. Basta con:

1. Abrir el `ax3201p01.fmem1` tal cual viene en el romset (el archivo
   encriptado real, el mismo que usa MAME/Flycast/la placa) en cualquier
   editor hexadecimal.
2. Ir al offset `0x4C23C`.
3. Si el byte ahí es `0x53`, cambiarlo a `0xD3`. (Si no es `0x53`, es una
   revisión de ROM distinta — no aplicar a ciegas.)
4. Guardar. Volver a comprimir junto con los `.mrom1-7` sin tocar en un
   `kofxi.zip`/el formato que use el emulador o el cart real.

## Cómo usarlo en el menú

1. Test/Service Mode → CONFIGURATION → GAME SETTINGS.
2. Page 1 → ">NEXT PAGE" (Test para confirmar) → Page 2.
3. Page 2 → ">NEXT PAGE" otra vez → ahora cae directo en **TIME RELEASE
   SETTINGS** (antes volvía a Page 1).
4. RELEASE TYPE → subir a **5** (todos los RELEASE CHARA slots).
5. SAVE&EXIT (persiste a la SRAM de backup).

## Efectos secundarios conocidos

- **Page 2 pierde su propio NEXT PAGE de vuelta a Page 1** (consecuencia
  directa de reusar esa instrucción). No es grave: re-entrar a GAME SETTINGS
  desde CONFIGURATION siempre arranca en Page 1 de nuevo.
- Tras usar TIME RELEASE y volver a GAME SETTINGS, el cursor puede quedar en
  una posición fuera de rango (fila invisible); un F2/Service extra lo
  corrige.
- **Colgado reproducible navegando hasta EXIT del System Menu tras tocar
  TIME RELEASE** (loop infinito en `BRA` cerca de `0x8C01029C`, file offset
  ~`0x39C`, muy cerca del vector de arranque). **Confirmado que esto pasa
  igual con la ROM original sin parchear** (mismo repro: Service Mode →
  System Menu → cursor en EXIT → Test) — no es un efecto del patch, es una
  mecánica preexistente (probablemente una inexactitud del driver de MAME
  con el micro-switch "9" usado como Service/Test, no necesariamente presente
  en hardware real; no verificado todavía en Flycast ni en placa real).
  **Workaround**: no navegar hasta el EXIT del System Menu en la misma
  sesión después de usar TIME RELEASE — hacer SAVE&EXIT y resetear/reiniciar
  directamente. El ajuste ya quedó grabado en SRAM.

## Metodología (para reproducir en otros gates similares)

El truco que lo resolvió rápido, sin adivinar direcciones a mano:

1. `save before.bin,<addr_base>,<len>` antes de una acción de UI puntual.
2. Hacer esa UNA acción (un solo botón).
3. `save after.bin,<addr_base>,<len>`.
4. Diff byte a byte fuera de MAME (`cmp -l` + mapeo a dirección SH-4). El
   ruido de otros sistemas corriendo en paralelo es sorprendentemente bajo si
   la ventana de tiempo es corta — en los dos casos de este documento, diff
   limpio de exactamente 1 byte.
5. Recién ahí poner un watchpoint de escritura (`wpset <addr>,1,w`) sobre la
   dirección real encontrada, para capturar el PC exacto que escribe — con
   eso ya se puede desensamblar el contexto con `scripts/sh4_disasm.py`
   (requiere `pip install capstone`; soporta `CS_ARCH_SH`/`CS_MODE_SH4`).
6. Para probar un valor candidato sin arriesgar nada: parchear el `.bin` de
   `save` con Python y volver a meterlo con `load archivo.bin,<addr_base>` —
   cambio puramente en RAM, se pierde con cualquier reset, cero riesgo.
