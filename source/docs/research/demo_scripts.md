# Bancos y tablas de las demos

## Conclusión actual

Los `.dmx` no contienen el guion de movimiento. Son contenedores de recursos:
una tabla de IDs, offsets y tamaños comprimidos que apunta a slices LZSS, los
cuales en este corpus producen MAZ/PVR.

La evidencia más fuerte de un banco de comandos está en:

| Archivo | Estructura confirmada | Interpretación actual |
| --- | --- | --- |
| `0492_dmg_cmn.dmb` | 339 offsets `u16`; 339 registros variables | Banco común de secuencias/comandos de demo |
| `0494_dmg_sys.dmb` | 16 offsets `u16`; 16 registros variables | Banco de secuencias/comandos del sistema |
| `0876_SeqRate.spb` | 5 offsets `u16` seguidos por tablas de valores | Ritmos/tasas de secuencia |
| `0877_sequencelevel.lv` | 9 offsets `u16` seguidos por tablas | Estados o niveles de secuencia |

Cada registro `.dmb` tiene longitud múltiplo de 6 bytes. En `dmg_cmn.dmb` hay
215 registros de 12 bytes, 64 de 24, 39 de 18, y algunos de hasta 48 bytes.
Por tanto, una representación útil es:

```text
u16 count
u16 offsets[count]

record:
    command[0]  // 6 bytes
    command[1]  // 6 bytes
    ...
```

El primer `u16` de cada comando se repite en grupos y funciona como candidato a
opcode/bandera. Los otros dos `u16` contienen parámetros o referencias. Por
ejemplo, los registros iniciales de `dmg_cmn.dmb` contienen secuencias de
comandos con valores `0x0001`, `0x0004`, `0x8000`, `0x8008`, `0x017c`, `0x012c`
y similares. Todavía no se asignan nombres semánticos a esos valores.

## Películas frente a scripts

Los archivos `*.M`, `*.Md` y `*.Mdp` tienen otra estructura consistente:

```text
u32 count
u32 data_offset
u32 descriptor[count]
padding hasta data_offset (normalmente alineado a 0x20)
payload de película/paquetes
```

Esto parece un índice de frames o paquetes de una película prerenderizada, no
un script de objetos. Por ejemplo:

| Archivo | Entradas | Inicio del payload |
| --- | ---: | ---: |
| `0456_Continue_Movie.M` | 3 | `0x20` |
| `0589_GameOver_Movie.M` | 1 | `0x20` |
| `0579_Ex_Movie.Mdp` | 80 | `0x160` |
| `0658_Order_Movie.Mdp` | 91 | `0x180` |
| `0870_Ranking_Movie.Md` | 28 | `0x80` |

Los nombres están referenciados literalmente por el ejecutable junto con
`dmg_cmn.dmb`, `dmg_sys.dmb`, `SequenceLevel.LVB` y `SeqRate.SPB`. Esto indica
que el loader y el intérprete están en el ejecutable, pero los datos de las
secuencias están fuera de él.

## Qué confirmó Ghidra

La primera pasada en Ghidra permitió separar dos cosas que el desensamblado
lineal mezclaba:

* `FUN_8c0bc214` no interpreta comandos DMB. Es un helper de montaje de
  recursos: construye nombres para `Port00_15.MLT`, `.snb` y `.osb`, abre los
  puertos y limpia sus handles al terminar.
* `FUN_8c0d7b76` es un selector/cargador de recursos. Lee un byte de una tabla
  indexada por el argumento, busca una de hasta `0x5d` entradas, calcula el
  tamaño alineado a `0x20`, reserva memoria, carga el recurso y luego llama al
  helper anterior. Sus tablas usan dos banderas por recurso; una decide si se
  consulta también un segundo byte y otra habilita una etapa adicional de
  carga.
* Las cadenas `dmg_cmn.dmb`, `dmg_sys.dmb`, `SequenceLevel.LVB` y
  `SeqRate.SPB` tienen referencias de datos en los pools de literales cercanos
  a `FUN_8c0d7b76`, pero no son evidencia suficiente para llamar “opcode” al
  primer `u16` de un registro DMB.

La conclusión operativa es que el reporte actual debe leerse como una
representación fiel de registros (`word0/word1/word2`), no como un lenguaje ya
descifrado. El próximo objetivo en Ghidra es encontrar el consumidor que
recorre el buffer ya cargado y correlacionar una entrada DMB con el estado de
la demo. Hasta obtener esa correlación, los nombres semánticos se mantienen
como hipótesis y no se codifican en el encoder.

## Herramienta reproducible

```bash
python3 scripts/report_demo_scripts.py fs_extracted
```

La herramienta sólo reporta estructura: offsets, tamaños, cantidad de átomos y
valores frecuentes. No modifica recursos ni afirma todavía qué opcode mueve un
personaje. Para generar el volcado navegable completo:

```bash
make demo-report
```

Esto crea `artifacts/demo_scripts/`, con un Markdown por cada `.dmb`, película,
SPB y LV. En los DMB, cada entrada queda expandida como una tabla de comandos
de seis bytes con sus tres palabras `u16`, en hexadecimal y decimal. Los
campos `kind?` y `offset?` de las películas están marcados explícitamente como
candidatos: todavía no son un formato confirmado.

## Próximo experimento

El paso siguiente es capturar en Flycast/GDB la lectura de `dmg_cmn.dmb` y
`dmg_sys.dmb`, y observar qué entrada se selecciona al avanzar una demo. Con
esa entrada se pueden comparar sus comandos de 6 bytes contra cambios de
posición, frame UNI, textura DMX y temporizador. Eso permitirá nombrar los
campos sin depender sólo de patrones estadísticos.
