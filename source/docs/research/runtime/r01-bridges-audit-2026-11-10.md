# R01 — auditoría de los cinco puentes semánticos (10-nov-2026)

**Alcance:** estado real de `082616`, `0844FC`, `08258C`, `076808` y `078F80`
tras el replay headless E1. **Resultado:** ninguno se puede retirar todavía con
el criterio §R01/§5; E1 da igualdad de estado, pero el replay Mac y la
aceptación runtime siguen siendo externos. No se editó código en la auditoría.

## Arquitectura de la delegación

```text
default_boot: A029 emitido 0x8C0991BE
  └─ uni_script_a029 ── 5 × uni_sec4_original_call ──► guest
       082616 · 0844FC · 08258C · 076808 · 078F80
opt-in caller: 0x8C0991BE = uni_a029_context_regs
  ├─ C: 082616/082664/0829AC, 0824B8, 0B1804, 079230
  ├─ C: 0844FC → 084142 → 0840FA
  ├─ C: 08258C (ComposeEvent=false deja 0A2060 guest)
  ├─ C: 076808 (6 callees guest), 078F80 (0CF610 ×13 + 079130 guest)
  └─ 0A2060 C sólo con ComposeEvent=true u override directo
```

## Estado por puente

| Puente | C / composición | Delegación restante | Qué falta |
|---|---|---|---|
| `082616` | `082616/082664/0829AC` | `0829AC` llama 6 callees sin C; `082D78` (parser) no compuesto; `082330` C sin comparar | C/exclusión de callees, parser, resume, IRQ natural |
| `0844FC` | cierre local `0844FC→084142→0840FA` completo | ninguno dentro del cierre | semántica FPU independiente, resume interno, aceptación |
| `08258C` | cola C + override directo `uni_a029_event_dispatch` | 38 callees + transformación tipo5; dispatcher entry-only | cerrar/excluir 38 callees y tipo5; fixture natural de `0A2060` |
| `076808` | coordinador C entry-only | 6 callees originales | C/exclusión de 6 callees, IRQ interna, natural |
| `078F80` | coordinador C entry-only | `0CF610` ×13 (C ya existe, no compuesto) y `079130` | componer `uni_8c0cf610`; C/exclusión de `079130` |

Ningún PASS dirigido retira un puente; el criterio exige composición/diferencial
y que deje de delegar, o una exclusión justificada.

## E1 — replay headless del caller compuesto

- Escenario `a029-resource-oswald-active-input-600.toml`, 600 frames.
- `none` vs `uni_a029_context_regs`, `KOFXI_STATE_HASH_EVERY=10`.
- **PASS:** 670 muestras compartidas, **0 diferencias** en RAM/VRAM/`Ctx`/
  ARAM; 6.967 entradas/retornos en `a029_context`, `082616`, `0829AC`,
  `0824B8`, `0B1804`, `079230`, `08258C`, `076808`, `078F80` y `0844FC`;
  `084142=6943`; `0840FA=0` (no ejercitada).
- **No cierra:** mismo runtime, sin Mac, sin IRQ real, sin reanudación y sin
  `0A2060` C (`ComposeEvent=false`). Detalle:
  [replay E1](r01-a029-context-headless-2026-11-10.md).

## Próximos experimentos headless

1. **E2 — `078F80`:** componer `0CF610` en los 13 sitios; 219 casos existentes;
   PASS con `original_callees=1` (`079130`) y `cell_c=1`.
2. **E3 — `0A2060` natural:** capturar entrada desde
   `a029-resource-oswald-active-input-600` y añadir modo `--natural` al
   verificador; después `08258C` tendrá el callee principal natural.
3. **E1 variante:** repetir con `uni_a029_context_regs,uni_a029_event_dispatch`
   (y `uni_a029_0a2060_regs`) para cubrir el dispatcher dentro de la corrida.

## Límites

- Auditoría estática; los PASS citados son publicados, no reejecutados.
- La RAM natural `a23fe` no se validó contra todas las identidades internas de
  cada verificador; el fallback es captura E3.
- El binario histórico `26b3ca…` ya no existe; los fixtures R01 son del build
  `f76979d9…`. No convierten el replay en aceptación independiente.

## Evidencia

- [E1 headless](r01-a029-context-headless-2026-11-10.md)
- [cierre transitivo](r01-transitive-closure-2026-11-10.md)
- [tablas EC94](r01-dispatch-tables-2026-11-10.md)
- `recomp/devices/uni_a029_context_abi.h`, `uni_manual.cpp:1414-1431,1526-1533`
- `decomp/kofxi/src/uni.c:2997,3009,3026,3028,3030` y `:10520`
