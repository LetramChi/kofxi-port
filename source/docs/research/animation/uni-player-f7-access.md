# Accesos estáticos al offset `player+0xF7`

El auditor busca un `mov.w` cuyo pool contiene `0x00F7` y un acceso
byte indexado inmediato con `r0` como desplazamiento. El registro base
se conserva, pero no se identifica automáticamente como player.

Lecturas directas: **67**; escrituras directas: **14**.

## Lecturas

| PC | Pool | Registro base | Registro de valor |
|---|---|---|---|
| `0x8C06E442` | `0x8C06E4C0` | `r6` | `r6` |
| `0x8C06E56C` | `0x8C06E59C` | `r6` | `r6` |
| `0x8C06E5FE` | `0x8C06E684` | `r6` | `r6` |
| `0x8C06E6C6` | `0x8C06E724` | `r5` | `r5` |
| `0x8C06E7EC` | `0x8C06E7FE` | `r6` | `r6` |
| `0x8C06E8F2` | `0x8C06E986` | `r6` | `r6` |
| `0x8C06E956` | `0x8C06E986` | `r6` | `r6` |
| `0x8C06EA22` | `0x8C06EA80` | `r5` | `r5` |
| `0x8C06EB3E` | `0x8C06EB5E` | `r6` | `r6` |
| `0x8C06EC38` | `0x8C06ECEA` | `r6` | `r6` |
| `0x8C06EC9C` | `0x8C06ECEA` | `r6` | `r6` |
| `0x8C06EE34` | `0x8C06EE54` | `r6` | `r6` |
| `0x8C079184` | `0x8C0791EC` | `r6` | `r6` |
| `0x8C07C87C` | `0x8C07C8B0` | `r5` | `r5` |
| `0x8C07CE5C` | `0x8C07CE78` | `r1` | `r1` |
| `0x8C07D57A` | `0x8C07D5B4` | `r5` | `r5` |
| `0x8C07D664` | `0x8C07D692` | `r5` | `r5` |
| `0x8C07D904` | `0x8C07D93C` | `r5` | `r5` |
| `0x8C07DA78` | `0x8C07DAC8` | `r5` | `r5` |
| `0x8C07E9A6` | `0x8C07E9CA` | `r5` | `r5` |
| `0x8C07EA60` | `0x8C07EA84` | `r5` | `r5` |
| `0x8C07F004` | `0x8C07F038` | `r5` | `r5` |
| `0x8C096248` | `0x8C0962AA` | `r6` | `r6` |
| `0x8C09BF34` | `0x8C09BF98` | `r5` | `r5` |
| `0x8C09BF8A` | `0x8C09BF98` | `r5` | `r5` |
| `0x8C09BFD4` | `0x8C09C03C` | `r5` | `r5` |
| `0x8C09C00E` | `0x8C09C03C` | `r5` | `r5` |
| `0x8C0B37B4` | `0x8C0B37E2` | `r5` | `r5` |
| `0x8C0B3896` | `0x8C0B38F0` | `r5` | `r5` |
| `0x8C0B3958` | `0x8C0B3990` | `r5` | `r5` |
| `0x8C0B3A3C` | `0x8C0B3A9A` | `r5` | `r5` |
| `0x8C0B3B22` | `0x8C0B3B80` | `r5` | `r5` |
| `0x8C0B3C0E` | `0x8C0B3C6C` | `r5` | `r5` |
| `0x8C0B3D44` | `0x8C0B3D8E` | `r5` | `r5` |
| `0x8C0B3E18` | `0x8C0B3E62` | `r5` | `r5` |
| `0x8C0B3ED8` | `0x8C0B3F10` | `r5` | `r5` |
| `0x8C0B3FB6` | `0x8C0B4000` | `r5` | `r5` |
| `0x8C0B4088` | `0x8C0B40D2` | `r5` | `r5` |
| `0x8C0B4166` | `0x8C0B41A8` | `r5` | `r5` |
| `0x8C0B4290` | `0x8C0B42DA` | `r5` | `r5` |
| `0x8C0B4364` | `0x8C0B43AE` | `r5` | `r5` |
| `0x8C0B4424` | `0x8C0B445C` | `r5` | `r5` |
| `0x8C0B4502` | `0x8C0B454C` | `r5` | `r5` |
| `0x8C0B45D4` | `0x8C0B461E` | `r5` | `r5` |
| `0x8C0B46B2` | `0x8C0B46F4` | `r5` | `r5` |
| `0x8C0B648C` | `0x8C0B64CE` | `r3` | `r2` |
| `0x8C0B7F46` | `0x8C0B7F64` | `r5` | `r5` |
| `0x8C0B96D8` | `0x8C0B971E` | `r1` | `r1` |
| `0x8C0BFEA6` | `0x8C0BFEE2` | `r2` | `r3` |
| `0x8C0DDC70` | `0x8C0DDCAA` | `r5` | `r5` |
| `0x8C0E2546` | `0x8C0E25C2` | `r2` | `r2` |
| `0x8C0E2558` | `0x8C0E25C2` | `r3` | `r1` |
| `0x8C0E2984` | `0x8C0E2A28` | `r6` | `r6` |
| `0x8C0E29B4` | `0x8C0E2A28` | `r6` | `r6` |
| `0x8C0E4518` | `0x8C0E4546` | `r6` | `r6` |
| `0x8C0E4578` | `0x8C0E45A2` | `r6` | `r6` |
| `0x8C0E45D8` | `0x8C0E463A` | `r6` | `r6` |
| `0x8C0E4610` | `0x8C0E463A` | `r6` | `r6` |
| `0x8C0E5352` | `0x8C0E537E` | `r6` | `r6` |
| `0x8C0E540A` | `0x8C0E546A` | `r6` | `r6` |
| `0x8C0E5520` | `0x8C0E5594` | `r6` | `r6` |
| `0x8C0E5686` | `0x8C0E56B2` | `r6` | `r6` |
| `0x8C0E57D8` | `0x8C0E5808` | `r6` | `r6` |
| `0x8C0E80E0` | `0x8C0E810E` | `r6` | `r6` |
| `0x8C0E8204` | `0x8C0E8236` | `r6` | `r6` |
| `0x8C0E8324` | `0x8C0E835C` | `r6` | `r6` |
| `0x8C0E8BFA` | `0x8C0E8C60` | `r6` | `r6` |

## Escrituras

| PC | Pool | Registro base | Registro de valor |
|---|---|---|---|
| `0x8C07966A` | `0x8C07968E` | `r3` | `r2` |
| `0x8C0996D2` | `0x8C0996F0` | `r2` | `r1` |
| `0x8C0AD58C` | `0x8C0AD59E` | `r3` | `r2` |
| `0x8C0C5C52` | `0x8C0C5C66` | `r2` | `r3` |
| `0x8C0DCC8A` | `0x8C0DCCCA` | `r3` | `r2` |
| `0x8C0DCCEA` | `0x8C0DCD08` | `r3` | `r2` |
| `0x8C0DCD7E` | `0x8C0DCD9C` | `r3` | `r2` |
| `0x8C0DCDAE` | `0x8C0DCDCC` | `r3` | `r2` |
| `0x8C0DCE6C` | `0x8C0DCEBA` | `r3` | `r2` |
| `0x8C0DCEE0` | `0x8C0DCF1C` | `r3` | `r2` |
| `0x8C0DDC38` | `0x8C0DDCAA` | `r3` | `r1` |
| `0x8C0DDCF4` | `0x8C0DDD14` | `r3` | `r2` |
| `0x8C0DDEA4` | `0x8C0DDEC2` | `r3` | `r2` |
| `0x8C0DDED4` | `0x8C0DDEF2` | `r3` | `r2` |

## Interpretación

La escritura en `0x8C07966C` pertenece a la rutina que comienza en `0x8C07961E`.
En esa rutina el mismo objeto recibe también valores en offsets contiguos
`+0xF6` y `+0xEA`, y `+0xF7` queda en cero; esto es evidencia fuerte de
inicialización del campo del jugador.

Hay además **10** escritores en la familia
`0x8C0DCC7A–0x8C0DDEC6`: todos reciben un puntero de objeto y actualizan
también un campo común en `+0x498`; alternan `+0xF7` entre cero y uno.
Es una familia candidata a actualización de estado del jugador, pero sus
callers aún deben cruzarse con player structs. Los otros escritores siguen
sin clasificación.

El dispatcher `0x8C0DCAA8` recibe el objeto en `r4`, limpia bits en
`object+0xF8` y usa la tabla `0x8C131BA8` para llamar handlers por bit
activo, entre ellos varios de esta familia. Esto conecta `+0xF7` con un
grupo de estado contiguo, pero no sustituye el cruce runtime del objeto.
Su pareja `0x8C0DC65A` activa bits en el mismo `object+0xF8` y usa la
tabla `0x8C131AA8`; el binario conserva así un dispatcher de alta y otro
de baja para el mismo grupo de estado.

## Callers del objeto

El wrapper `0x8C075952` llama directamente a `0x8C0DC6B4` y conserva
`r4` sin transformación. Además, `0x8C0AAD2C` encadena sobre el mismo
puntero `0x8C076808`, `0x8C0DC6B4`, `0x8C0B1804` y `0x8C078F80`,
recargando `r4` antes de cada llamada.

La rutina `0x8C0DC6B4` limpia `+0xFC`, normaliza `+0x498/+0x49C`,
prepara tres subregistros y termina despachando bits de `+0xF8`.
Esto confirma un objeto de estado con ciclo de inicialización y
despacho; todavía no identifica de forma exclusiva al personaje Ash
ni sustituye la captura runtime del puntero.

## Enlace con la tabla de descriptores

`0x8C0CAD06` pasa el payload del slot seleccionado a `0x8C07961E`.
Esa rutina escribe el descriptor en `+0xDC` y, en el mismo payload,
inicializa `+0xEA`, `+0xEC`, `+0xF0`, `+0xF2`, `+0xF4`, `+0xFF`,
`+0xF6` y `+0xF7`. La tabla fuente es `0x8C27CC0C + 0x1F8*g + 4*s`.
Esto vincula estáticamente `+0xF7` con el Character Descriptor
payload del slot; la identidad del objeto durante una pelea aún debe
confirmarse con una captura runtime.
