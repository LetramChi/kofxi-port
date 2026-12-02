# R01 lateral — limpieza de objetos `0A082E` / `0A0906` (09-nov-2026)

**Alcance:** llevar `0A082E` y `0A0906` de C escrito a C comparado mediante un
contrato sintético con los puentes reales. **No cierra R01** ni retira los
cuatro callsites resource-table.

## Identidad

| Dato | Valor |
|---|---|
| Commit de partida | `f0d5484` + cambios de este lote |
| Build | `linux-x86_64-release`, gcc 12.2, Docker `kof02um-build:bookworm` |
| Intérprete | `DREAM_DEV_INTERPRETER=ON` |
| ROM | `decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |

## Cobertura

`0A082E` tiene dos modos:

- `kind != 0`: lee el puntero de `0x8C27D580 + index*4`, obtiene el recurso y
  llama a `0A0648(recurso)`; después marca y limpia el registro de
  `0x8C27D598 + index*4`.
- `kind == 0`: lee el recurso de `0x8C27D3F0 + index*4`, llama a `0x8C01CFA8`,
  y marca/limpia el registro de `0x8C27D480 + index*8`.

`0A0906` barre los 6 registros de la primera lista y los 32 de la segunda.

El verificador `recomp/tools/verify_uni_object_cleanup.cpp` construye un estado
sintético con listas y registros, ejecuta el cuerpo emitido y el C, y compara:

- accesos ordenados (lecturas y escrituras) por encima de `0x8C120000`;
- RAM completa de 16 MiB salvo la ventana de pila privada;
- ejecución real de los puentes `0A0648`, `0x8C01CFA8` y `0x8C0336A8`;
- las dos variantes de registro (presente/ausente) y los índices 0–5 / 0–31.

Para aislar la lógica de limpieza se fija `0x8C13E044 = 0`: las llamadas a
`0x8C01CFA8` toman la rama de sistema nulo y no encolan trabajo. La ruta de
cola con éxito queda fuera de este contrato.

## Resultado

```text
PASS: 78 cases; 0A082E kind1/kind0 and 0A0906 cleanup, C vs emitted with real
      0A0648/0x8C01CFA8/0x8C0336A8 bridges, ordered accesses and full RAM
      except private stack.
```

Registrado en CTest como `kofxi.uni_object_cleanup.contract` cuando
`KOFXI_VERIFY_ROM` está definido.

## Límites

- No es una captura natural: el estado inicial es sintético y el sistema está
  a cero. No cubre cola con éxito, contadores ni tareas reales.
- No se comparan ciclos ni IRQ; los cuerpos C de esta cadena no son
  transcripciones de registros.
- `0A0648` y `0x8C01CFA8` siguen siendo dependencias originales; solo se
  ejecutaron como oráculo.
- `0A082E`/`0A0906` no son los cuatro pendientes de R01. Tener el callee en C
  no demuestra la ruta que los llama.

## Reproducción

```sh
docker run --rm -v "$PWD":/work -w /work/recomp kof02um-build:bookworm \
  bash -lc 'cmake --preset linux-x86_64-release \
              -DKOFXI_VERIFY_ROM=/work/decrypted/ax3201p01.fmem1.dec && \
            cmake --build ../build/recomp --parallel 8 \
              --target kofxi_verify_uni_object_cleanup'

./build/recomp/kofxi_verify_uni_object_cleanup decrypted/ax3201p01.fmem1.dec
```
