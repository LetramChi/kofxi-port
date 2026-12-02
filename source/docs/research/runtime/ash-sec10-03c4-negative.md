# Control negativo de Sec10 `0x03C4` en Ash

Se intentó alcanzar `anim185/seq45`, enlazado estáticamente a `actionID 208`
(Germinal de Ash):

```text
frame_id = 625
xflags   = 0x03C4
extra    = 6c 00 73 62 00 00 cc 00
```

La sonda verificó el payload en RAM con `kofxi_2.state`. Primero se probó una
secuencia provisional `A → B → C → D → 236236E`:

```bash
python3 scripts/run_gato_extra_reader.py \
  --slot 2 --uni fs_extracted/0004_0000.UNI \
  --anim-id 185 --seq 45 --expected-xflags 0x03C4 \
  --seconds 8 --hits 10 --exact-read --trace-handlers \
  --motion sequence-236236 --button BTN_TR
```

Resultado: `reader_hits=0`, `target_record_hits=0`.

Después se añadió el modo `--motion sans-coulottes`, que mantiene los cuatro
botones simultáneamente durante 180 ms antes de enviar `236236E`:

```bash
python3 scripts/run_gato_extra_reader.py \
  --slot 2 --uni fs_extracted/0004_0000.UNI \
  --anim-id 185 --seq 45 --expected-xflags 0x03C4 \
  --seconds 9 --hits 10 --exact-read --trace-handlers \
  --motion sans-coulottes --button BTN_TR
```

La repetición también produjo `reader_hits=0`, `target_record_hits=0`.

Esto no clasifica el payload como no utilizado. Las dos secuencias no
confirmaron que Ash estuviera en el estado runtime previo necesario, por lo
que el resultado solo prueba que esos protocolos no alcanzaron el registro.
Hace falta una captura que confirme primero el estado de Sans-Culottes y
después dispare `actionID 208`, manteniendo el watchpoint armado desde el
comienzo.
