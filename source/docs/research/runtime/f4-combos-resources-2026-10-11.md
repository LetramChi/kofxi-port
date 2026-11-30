# Lote de combos y recursos: cobertura, cuerpos y activacion (11 octubre 2026)

## Cobertura

`scripts/uni_coverage.py` desde las semillas del lote (lector de parametro externo `0x8C0BCFEE`,
parametro escalado `0x8C0A500C`, escala de receptor `0x8C0A522C`, escala de cubo de dano
`0x8C0A52CA`, efecto de dano `0x8C0A5378`, ataque normal `0x8C07FF10`): 15 funciones alcanzables en
dos niveles, nueve con cuerpo y **solo dos sin cuerpo**.

## Cuerpos nuevos, verificados

| cuerpo | instrucciones | evidencia |
|---|---|---|
| `0x8C0A3A18` | 30 | 1 entrada real (escenario `f3-ash-b-hit-oswald`) |
| `0x8C0BCF8C` | 44 | 1 entrada real (frame 6040, r4=0x105) |

Ambos transcritos con `scripts/uni_transcode.py`.

## Activacion y validacion

El pipeline de combate (`uni_record_contact_pair`, `uni_combat_scaled_parameter`,
`uni_combat_receiver_scale`, `uni_combat_damage_bucket_scale`, `uni_combat_compute_damage_effect`)
entra en el arranque por defecto. Validado con el binario final, arranque por defecto contra
`KOFXI_C_FUNCS=none`, muestras por frame identicas por SHA-256 y eventos sin diferencia:

| ruta | muestras | eventos | cuerpos C entrados |
|---|---|---|---|
| `f4-movement-ash-oswald` | 480/480 | 447/447 | 16 |
| `f3-ash-b-hit-oswald` | 360/360 | 384/384 | 18 (los dos del pipeline entran aqui) |
| `ash-vs-kim` | 1200/1200 | 805/805 | 16 |

Esto eleva el arranque por defecto a **21 cuerpos** (4 del tramo, 11 del movimiento, 1 de contacto,
5 del pipeline de combate).

## Limite

El lote pide ademas "misma evolucion de estados y contadores" para cancelaciones, medidores,
hitstop/hitstun y escalados: hace falta una **celda propia** (candidatos: escenarios
`shen-supercancel-resources-*`, que ejercitan medidores y supercancelacion) y el inventario de los
cuerpos de hitstop, que no estan identificados con direccion todavia.

## Celda de matriz del lote

`f4-combos-shen-supercancel` en `docs/research/runtime/f4-mechanic-matrix-spec.toml`:
escenario `shen-warmup-grab-supercancel-adelheid.toml`, **2500 frames**, candidato `all`, declarada
`boot_activated=true`. Resultado del runner: `pass | aceptado=True`, con `sample_frames=2500`.

**Por que esa ruta y no la grabada de 360 frames**: el escenario de 360 frames selecciona 206/207
pero no llega al 216, asi que no puede establecer la condicion declarada (cancelacion en super y
medidores consumidos). La ruta de calentamiento si: alcanza la seleccion 216 en el frame 2326 y el
contacto de super en el 2360, segun `f4-shen-warmup-supercancel-2026-10-10.md`.

**Cuerpos que entran en esa ruta**: `uni_record_contact_pair` y `uni_combat_compute_damage_effect`
(los otros tres del pipeline no se ejecutan en ella: la celda mide la cancelacion en super, no la
escala de receptor ni la de cubo de dano, que tienen sus propios diferenciales dirigidos).
