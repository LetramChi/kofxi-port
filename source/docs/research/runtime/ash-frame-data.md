# Matriz de frame data de combate de Ash

Esta tabla prioriza datos de combate. Los tiempos derivados de
cajas explícitas en Sec10 son candidatos estáticos; no se llaman
confirmados hasta compararlos con runtime. Los campos sin captura
controlada permanecen `unknown`.

Acciones: **642**; tiempos candidatos: **90**; tiempos desconocidos: **552**.

Interacción runtime confirmada para Ash actionID 188 (Ventose LP) e Iori actionID 191: contactos recíprocos de cajas tipo 0x10 en +88; en +89 Ash desactiva las cajas de su proyectil e Iori retira el suyo. La vida permanece 112/112; ambos controles individuales sí dañan. Las reglas universales de prioridad/resistencia quedan pendientes. Ver [evidencia del contacto](projectile-clash-ash-iori-2026-10-10.md).

La acción 189 pasa un control C-vs-SH-4 de 180 frames: dos contactos en +119/+120 y vida de Iori 112→103→96 en +121/+122. Ver [proyectil fuerte](f4-ash-strong-projectile-2026-10-10.md).

**Triadas medidas en el recomp (19-oct-2026).** Las acciones 88 y 91 tienen contadores observados en golpes controlados del recomp (whiff/hit/bloqueo). El **stun** y el **blockstun** son estables. El **daño lleva un término aleatorio de ±4 %** y además el recomp no reproduce la dependencia del receptor: da 7 contra cualquiera para la 91 donde el original medía 6/4/5 (Oswald/Benimaru/Gato). Hasta cerrar ese hueco de datos, el daño del recomp no sube a `confirmed`. Ver [triadas de frame data](ash-frame-data-triads-2026-10-19.md).

| actionID | Movimiento | Sec4 | animID | Startup | Active | Recovery | Daño hit | Daño block | Hitstun | Blockstun | Cancel |
|---:|---|---:|---|---:|---|---:|---|---|---|---|---|
| 0 | Idle | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 1 | Walk forward | 1 | `[1]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 2 | Walk back | 2 | `[2]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 3 | taunt | 3 | `[366]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 4 | crouch (from standing) | 4 | `[19]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 5 | Crouch | 5 | `[21]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 6 | actionID 6 (unclassified) | 6 | `[20]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 7 | idle (alt) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 8 | actionID 8 (unclassified) | 7 | `[3]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 9 | actionID 9 (unclassified) | 8 | `[3]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 10 | actionID 10 (unclassified) | 9 | `[3]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 11 | jump neutral | 10 | `[4, 5]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 12 | jump fwd | 11 | `[7, 8]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 13 | jump back | 12 | `[9, 10]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 14 | small jump neutral | 13 | `[12, 13]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 15 | small jump fwd | 14 | `[15, 16]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 16 | small jump back | 15 | `[17, 18]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 17 | long jump neutral | 13 | `[12, 13]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 18 | long jump fwd | 14 | `[15, 16]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 19 | long jump back | 15 | `[17, 18]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 20 | jump land | 10 | `[4, 5]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 21 | jump land (alt) | 11 | `[7, 8]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 22 | actionID 22 (unclassified) | 12 | `[9, 10]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 23 | actionID 23 (unclassified) | 16 | `[6]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 24 | actionID 24 (unclassified) | 17 | `[6]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 25 | actionID 25 (unclassified) | 18 | `[6]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 26 | actionID 26 (unclassified) | 107 | `[7, 8]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 27 | roll fwd | 42 | `[42, 43, 44]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 28 | roll back | 43 | `[45, 46, 47]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 29 | actionID 29 (unclassified) | 19 | `[36]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 30 | run | 20 | `[37]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 31 | actionID 31 (unclassified) | 21 | `[38]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 32 | actionID 32 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 33 | actionID 33 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 34 | actionID 34 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 35 | backdash | 22 | `[39, 40, 41]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 36 | actionID 36 (unclassified) | 23 | `[59]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 37 | actionID 37 (unclassified) | 24 | `[22]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 38 | actionID 38 (unclassified) | 25 | `[23]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 39 | actionID 39 (unclassified) | 26 | `[24]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 40 | blockstun stand | 27 | `[25]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 41 | actionID 41 (unclassified) | 28 | `[25]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 42 | blockstun stand end | 29 | `[26]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 43 | blockstun crouch | 30 | `[30]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 44 | actionID 44 (unclassified) | 31 | `[31]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 45 | actionID 45 (unclassified) | 32 | `[31]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 46 | actionID 46 (unclassified) | 33 | `[32]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 47 | actionID 47 (unclassified) | 34 | `[27]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 48 | actionID 48 (unclassified) | 35 | `[28]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 49 | actionID 49 (unclassified) | 36 | `[28]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 50 | actionID 50 (unclassified) | 37 | `[29]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 51 | actionID 51 (unclassified) | 38 | `[33]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 52 | actionID 52 (unclassified) | 39 | `[34]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 53 | actionID 53 (unclassified) | 40 | `[34]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 54 | actionID 54 (unclassified) | 41 | `[35]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 55 | actionID 55 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 56 | actionID 56 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 57 | actionID 57 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 58 | actionID 58 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 59 | actionID 59 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 60 | actionID 60 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 61 | actionID 61 (unclassified) | 44 | `[48, 49, 50]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 62 | actionID 62 (unclassified) | 45 | `[51, 52, 53]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 63 | actionID 63 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 64 | actionID 64 (unclassified) | 46 | `[67]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 65 | actionID 65 (unclassified) | 47 | `[68]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 66 | tag out | 48 | `[64, 65]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 67 | actionID 67 (unclassified) | 49 | `[66]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 68 | actionID 68 (unclassified) | 54 | `[73]` | 0? | 3? | 0? | unknown | unknown | unknown | unknown | unknown |
| 69 | actionID 69 (unclassified) | 55 | `[74]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 70 | actionID 70 (unclassified) | 56 | `[75]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 71 | actionID 71 (unclassified) | 57 | `[76]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 72 | actionID 72 (unclassified) | 54 | `[73]` | 0? | 3? | 0? | unknown | unknown | unknown | unknown | unknown |
| 73 | actionID 73 (unclassified) | 55 | `[74]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 74 | actionID 74 (unclassified) | 56 | `[75]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 75 | actionID 75 (unclassified) | 57 | `[76]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 76 | actionID 76 (unclassified) | 58 | `[372]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 77 | actionID 77 (unclassified) | 59 | `[373]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 78 | actionID 78 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 79 | actionID 79 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 80 | actionID 80 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 81 | actionID 81 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 82 | actionID 82 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 83 | actionID 83 (unclassified) | 50 | `[71]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 84 | actionID 84 (unclassified) | 51 | `[72]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 85 | actionID 85 (unclassified) | 52 | `[69]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 86 | actionID 86 (unclassified) | 53 | `[70]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 87 | actionID 87 (unclassified) | 104 | `[63]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 88 | Standing close LP | 60 | `[80]` | 6? | 3? | 5? | unknown | unknown | unknown | unknown | unknown |
| 89 | Standing LP | 61 | `[81]` | 4? | 4? | 6? | unknown | unknown | unknown | unknown | unknown |
| 90 | Crouching LP | 62 | `[85]` | 4? | 2? | 5? | unknown | unknown | unknown | unknown | unknown |
| 91 | Standing close LK | 63 | `[86]` | 8? | 3? | 14? | 6 (confirmed) | unknown | 8 (confirmed) | unknown | ['action:184'] (confirmed) |
| 92 | Standing LK | 64 | `[87]` | 9? | 7? | 5? | unknown | unknown | unknown | unknown | unknown |
| 93 | Crouching LK | 65 | `[91]` | 4? | 2? | 8? | unknown | unknown | unknown | unknown | unknown |
| 94 | Standing close HP | 66 | `[92]` | 5? | 2? | 16? | unknown | unknown | unknown | unknown | unknown |
| 95 | Standing HP | 67 | `[93]` | 9? | 2? | 16? | unknown | unknown | unknown | unknown | unknown |
| 96 | Crouching HP | 68 | `[97]` | 8? | 4? | 19? | unknown | unknown | unknown | unknown | unknown |
| 97 | Standing close HK | 69 | `[98]` | 5? | 3? | 19? | unknown | unknown | unknown | unknown | unknown |
| 98 | Standing HK | 70 | `[99]` | 15? | 6? | 12? | unknown | unknown | unknown | unknown | unknown |
| 99 | Crouching HK (sweep) | 71 | `[103]` | 11? | 4? | 16? | unknown | unknown | unknown | unknown | unknown |
| 100 | j.A (N) | 72 | `[82]` | 5? | 7? | 9? | unknown | unknown | unknown | unknown | unknown |
| 101 | j.A (F) | 73 | `[83]` | 5? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 102 | j.A (B) | 74 | `[84]` | 5? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 103 | j.B (N) | 75 | `[88]` | 5? | 11? | 8? | unknown | unknown | unknown | unknown | unknown |
| 104 | j.B (F) | 76 | `[89]` | 5? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 105 | j.B (B) | 77 | `[90]` | 5? | 6? | 11? | unknown | unknown | unknown | unknown | unknown |
| 106 | j.C (N) | 78 | `[94]` | 6? | 6? | 14? | unknown | unknown | unknown | unknown | unknown |
| 107 | j.C (F) | 79 | `[95]` | 6? | 6? | 14? | unknown | unknown | unknown | unknown | unknown |
| 108 | j.C (B) | 80 | `[96]` | 6? | 5? | 14? | unknown | unknown | unknown | unknown | unknown |
| 109 | j.D (N) | 81 | `[100]` | 11? | 11? | 11? | unknown | unknown | unknown | unknown | unknown |
| 110 | j.D (F) | 82 | `[101]` | 10? | 10? | 11? | unknown | unknown | unknown | unknown | unknown |
| 111 | j.D (B) | 83 | `[102]` | 11? | 10? | 11? | unknown | unknown | unknown | unknown | unknown |
| 112 | sj.A (N) | 84 | `[104]` | 5? | 8? | 9? | unknown | unknown | unknown | unknown | unknown |
| 113 | sj.A (F) | 85 | `[105]` | 5? | 8? | 9? | unknown | unknown | unknown | unknown | unknown |
| 114 | sj.A (B) | 86 | `[106]` | 5? | 8? | 9? | unknown | unknown | unknown | unknown | unknown |
| 115 | sj.B (N) | 87 | `[107]` | 5? | 4? | 6? | unknown | unknown | unknown | unknown | unknown |
| 116 | sj.B (F) | 88 | `[108]` | 5? | 4? | 6? | unknown | unknown | unknown | unknown | unknown |
| 117 | sj.B (B) | 89 | `[109]` | 5? | 4? | 6? | unknown | unknown | unknown | unknown | unknown |
| 118 | sj.C (N) | 90 | `[110]` | 10? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 119 | sj.C (F) | 91 | `[111]` | 10? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 120 | sj.C (B) | 92 | `[112]` | 10? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 121 | sj.D (N) | 93 | `[113]` | 9? | 5? | 11? | unknown | unknown | unknown | unknown | unknown |
| 122 | sj.D (F) | 94 | `[114]` | 9? | 5? | 11? | unknown | unknown | unknown | unknown | unknown |
| 123 | sj.D (B) | 95 | `[115]` | 9? | 5? | 11? | unknown | unknown | unknown | unknown | unknown |
| 124 | lj.A (N) | 84 | `[104]` | 5? | 8? | 9? | unknown | unknown | unknown | unknown | unknown |
| 125 | lj.A (F) | 85 | `[105]` | 5? | 8? | 9? | unknown | unknown | unknown | unknown | unknown |
| 126 | lj.A (B) | 86 | `[106]` | 5? | 8? | 9? | unknown | unknown | unknown | unknown | unknown |
| 127 | lj.B (N) | 87 | `[107]` | 5? | 4? | 6? | unknown | unknown | unknown | unknown | unknown |
| 128 | lj.B (F) | 88 | `[108]` | 5? | 4? | 6? | unknown | unknown | unknown | unknown | unknown |
| 129 | lj.B (B) | 89 | `[109]` | 5? | 4? | 6? | unknown | unknown | unknown | unknown | unknown |
| 130 | lj.C (N) | 90 | `[110]` | 10? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 131 | lj.C (F) | 91 | `[111]` | 10? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 132 | lj.C (B) | 92 | `[112]` | 10? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 133 | lj.D (N) | 93 | `[113]` | 9? | 5? | 11? | unknown | unknown | unknown | unknown | unknown |
| 134 | lj.D (F) | 94 | `[114]` | 9? | 5? | 11? | unknown | unknown | unknown | unknown | unknown |
| 135 | lj.D (B) | 95 | `[115]` | 9? | 5? | 11? | unknown | unknown | unknown | unknown | unknown |
| 136 | actionID 136 (unclassified) | 72 | `[82]` | 5? | 7? | 9? | unknown | unknown | unknown | unknown | unknown |
| 137 | actionID 137 (unclassified) | 73 | `[83]` | 5? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 138 | actionID 138 (unclassified) | 74 | `[84]` | 5? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 139 | actionID 139 (unclassified) | 75 | `[88]` | 5? | 11? | 8? | unknown | unknown | unknown | unknown | unknown |
| 140 | actionID 140 (unclassified) | 76 | `[89]` | 5? | 6? | 10? | unknown | unknown | unknown | unknown | unknown |
| 141 | actionID 141 (unclassified) | 77 | `[90]` | 5? | 6? | 11? | unknown | unknown | unknown | unknown | unknown |
| 142 | actionID 142 (unclassified) | 78 | `[94]` | 6? | 6? | 14? | unknown | unknown | unknown | unknown | unknown |
| 143 | actionID 143 (unclassified) | 79 | `[95]` | 6? | 6? | 14? | unknown | unknown | unknown | unknown | unknown |
| 144 | actionID 144 (unclassified) | 80 | `[96]` | 6? | 5? | 14? | unknown | unknown | unknown | unknown | unknown |
| 145 | actionID 145 (unclassified) | 81 | `[100]` | 11? | 11? | 11? | unknown | unknown | unknown | unknown | unknown |
| 146 | actionID 146 (unclassified) | 82 | `[101]` | 10? | 10? | 11? | unknown | unknown | unknown | unknown | unknown |
| 147 | actionID 147 (unclassified) | 83 | `[102]` | 11? | 10? | 11? | unknown | unknown | unknown | unknown | unknown |
| 148 | actionID 148 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 149 | actionID 149 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 150 | actionID 150 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 151 | actionID 151 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 152 | actionID 152 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 153 | actionID 153 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 154 | actionID 154 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 155 | actionID 155 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 156 | actionID 156 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 157 | actionID 157 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 158 | actionID 158 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 159 | actionID 159 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 160 | Standing E (Blow-Off) | 96 | `[116]` | 12? | 3? | 24? | unknown | unknown | unknown | unknown | unknown |
| 161 | j.E (N) | 97 | `[117]` | 8? | 4? | 21? | unknown | unknown | unknown | unknown | unknown |
| 162 | j.E (F) | 98 | `[117]` | 8? | 4? | 21? | unknown | unknown | unknown | unknown | unknown |
| 163 | j.E (B) | 99 | `[117]` | 8? | 4? | 21? | unknown | unknown | unknown | unknown | unknown |
| 164 | j.E (sjN) | 100 | `[118]` | 8? | 4? | 21? | unknown | unknown | unknown | unknown | unknown |
| 165 | j.E (sjF) | 101 | `[118]` | 8? | 4? | 21? | unknown | unknown | unknown | unknown | unknown |
| 166 | j.E (sjB) | 102 | `[118]` | 8? | 4? | 21? | unknown | unknown | unknown | unknown | unknown |
| 167 | actionID 167 (unclassified) | 103 | `[62]` | 5? | 6? | 28? | unknown | unknown | unknown | unknown | unknown |
| 168 | actionID 168 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 169 | actionID 169 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 170 | actionID 170 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 171 | recovery roll | 105 | `[77, 78, 79]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 172 | actionID 172 (unclassified) | 106 | `[121, 122, 123]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 173 | actionID 173 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 174 | actionID 174 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 175 | actionID 175 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 176 | throw C (hit) | 108 | `[128]` | 37? | 1? | 39? | unknown | unknown | unknown | unknown | unknown |
| 177 | actionID 177 (unclassified) | 127 | `[128]` | 37? | 1? | 39? | unknown | unknown | unknown | unknown | unknown |
| 178 | actionID 178 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 179 | actionID 179 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 180 | actionID 180 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 181 | actionID 181 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 182 | actionID 182 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 183 | actionID 183 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 184 | Messidor (overhead) | 109 | `[129]` | 15? | 2? | 20? | 9 (confirmed) | unknown | unknown | unknown | unknown |
| 185 | 6A (cancelled) | 110 | `[130]` | 10? | 2? | 20? | unknown | unknown | unknown | unknown | unknown |
| 186 | Floreal | 111 | `[131]` | 15? | 2? | 17? | unknown | unknown | unknown | unknown | unknown |
| 187 | Prairial | 112 | `[133]` | 8? | 6? | 13? | unknown | unknown | unknown | unknown | unknown |
| 188 | Ventose LP | 113 | `[136]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 189 | [4]6+C (proj hy) | 114 | `[139]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 190 | Nivose LK | 115 | `[143, 144]` | 2? | 1+[1]+2? | 32? | unknown | unknown | unknown | unknown | unknown |
| 191 | Nivose HK | 116 | `[146, 147]` | 6? | 1+[1]+3? | 32? | unknown | unknown | unknown | unknown | unknown |
| 192 | 426+C (cmd grab) | 117 | `[150]` | 8? | 2? | 38? | unknown | unknown | unknown | unknown | unknown |
| 193 | Thermidor | 118 | `[154]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 194 | 236236K (super kicks) | 119 | `[151, 152]` | 30? | 2+[1]+1+[19]+1+[1]+1+[19]+1+[1]+1? | 30? | unknown | unknown | unknown | unknown | unknown |
| 195 | Sans-Culottes | 120 | `[157]` | 18? | 2? | 44? | unknown | unknown | unknown | unknown | unknown |
| 196 | SC recovery | 121 | `[158]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 197 | SC [4]6+A | 122 | `[136]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 198 | SC [4]6+C | 123 | `[139]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 199 | SC [2]8+B | 124 | `[173, 144]` | 2? | 1+[1]+2? | 32? | unknown | unknown | unknown | unknown | unknown |
| 200 | SC [2]8+D | 125 | `[174, 147]` | 6? | 5? | 32? | unknown | unknown | unknown | unknown | unknown |
| 201 | SC grab connect | 126 | `[149]` | 9? | 2+[7]+2+[12]+3? | 25? | unknown | unknown | unknown | unknown | unknown |
| 202 | SC 6A (overhead) | 128 | `[176]` | 15? | 2? | 20? | unknown | unknown | unknown | unknown | unknown |
| 203 | SC 6A (cancelled) | 129 | `[177]` | 10? | 2? | 20? | unknown | unknown | unknown | unknown | unknown |
| 204 | SC 4B | 130 | `[179]` | 15? | 2? | 17? | unknown | unknown | unknown | unknown | unknown |
| 205 | SC 4D | 131 | `[181]` | 8? | 6? | 13? | unknown | unknown | unknown | unknown | unknown |
| 206 | SC 236236P | 132 | `[154]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 207 | SC 236236K | 133 | `[151, 152]` | 30? | 2+[1]+1+[19]+1+[1]+1+[19]+1+[1]+1? | 30? | unknown | unknown | unknown | unknown | unknown |
| 208 | Germinal | 134 | `[185]` | 38? | 2? | 64? | unknown | unknown | unknown | unknown | unknown |
| 209 | Germinal follow-up | 135 | `[186]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 210 | actionID 210 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 211 | actionID 211 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 212 | actionID 212 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 213 | actionID 213 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 214 | actionID 214 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 215 | actionID 215 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 216 | actionID 216 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 217 | actionID 217 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 218 | actionID 218 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 219 | actionID 219 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 220 | actionID 220 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 221 | actionID 221 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 222 | actionID 222 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 223 | actionID 223 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 224 | actionID 224 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 225 | actionID 225 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 226 | actionID 226 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 227 | actionID 227 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 228 | actionID 228 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 229 | actionID 229 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 230 | actionID 230 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 231 | actionID 231 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 232 | actionID 232 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 233 | actionID 233 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 234 | actionID 234 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 235 | actionID 235 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 236 | actionID 236 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 237 | actionID 237 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 238 | actionID 238 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 239 | actionID 239 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 240 | actionID 240 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 241 | actionID 241 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 242 | actionID 242 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 243 | actionID 243 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 244 | actionID 244 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 245 | actionID 245 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 246 | actionID 246 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 247 | actionID 247 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 248 | actionID 248 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 249 | actionID 249 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 250 | actionID 250 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 251 | actionID 251 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 252 | actionID 252 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 253 | actionID 253 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 254 | actionID 254 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 255 | actionID 255 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 256 | actionID 256 (unclassified) | 181 | `[354, 355]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 257 | actionID 257 (unclassified) | 182 | `[358, 359]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 258 | actionID 258 (unclassified) | 183 | `[360, 361]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 259 | actionID 259 (unclassified) | 184 | `[362, 363]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 260 | actionID 260 (unclassified) | 185 | `[364, 365]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 261 | actionID 261 (unclassified) | 186 | `[370, 371]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 262 | actionID 262 (unclassified) | 187 | `[336, 337]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 263 | actionID 263 (unclassified) | 188 | `[338, 339]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 264 | actionID 264 (unclassified) | 189 | `[340, 341]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 265 | actionID 265 (unclassified) | 190 | `[342, 343]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 266 | actionID 266 (unclassified) | 191 | `[344, 345]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 267 | actionID 267 (unclassified) | 192 | `[346, 347]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 268 | actionID 268 (unclassified) | 193 | `[348, 349]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 269 | actionID 269 (unclassified) | 194 | `[350, 351]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 270 | actionID 270 (unclassified) | 195 | `[366]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 271 | actionID 271 (unclassified) | 196 | `[367]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 272 | actionID 272 (unclassified) | 197 | `[368]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 273 | actionID 273 (unclassified) | 198 | `[369]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 274 | actionID 274 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 275 | actionID 275 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 276 | actionID 276 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 277 | actionID 277 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 278 | actionID 278 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 279 | actionID 279 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 280 | actionID 280 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 281 | actionID 281 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 282 | actionID 282 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 283 | actionID 283 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 284 | actionID 284 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 285 | actionID 285 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 286 | actionID 286 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 287 | actionID 287 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 288 | actionID 288 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 289 | actionID 289 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 290 | actionID 290 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 291 | actionID 291 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 292 | actionID 292 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 293 | actionID 293 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 294 | actionID 294 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 295 | actionID 295 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 296 | actionID 296 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 297 | actionID 297 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 298 | actionID 298 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 299 | actionID 299 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 300 | actionID 300 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 301 | actionID 301 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 302 | actionID 302 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 303 | actionID 303 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 304 | actionID 304 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 305 | actionID 305 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 306 | actionID 306 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 307 | actionID 307 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 308 | actionID 308 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 309 | actionID 309 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 310 | actionID 310 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 311 | actionID 311 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 312 | actionID 312 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 313 | actionID 313 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 314 | actionID 314 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 315 | actionID 315 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 316 | actionID 316 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 317 | actionID 317 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 318 | actionID 318 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 319 | actionID 319 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 320 | actionID 320 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 321 | actionID 321 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 322 | actionID 322 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 323 | actionID 323 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 324 | actionID 324 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 325 | actionID 325 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 326 | actionID 326 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 327 | actionID 327 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 328 | actionID 328 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 329 | actionID 329 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 330 | actionID 330 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 331 | actionID 331 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 332 | actionID 332 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 333 | actionID 333 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 334 | actionID 334 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 335 | actionID 335 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 336 | actionID 336 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 337 | actionID 337 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 338 | actionID 338 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 339 | actionID 339 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 340 | actionID 340 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 341 | actionID 341 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 342 | actionID 342 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 343 | actionID 343 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 344 | actionID 344 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 345 | actionID 345 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 346 | actionID 346 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 347 | actionID 347 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 348 | actionID 348 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 349 | actionID 349 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 350 | actionID 350 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 351 | actionID 351 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 352 | actionID 352 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 353 | actionID 353 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 354 | actionID 354 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 355 | actionID 355 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 356 | actionID 356 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 357 | actionID 357 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 358 | actionID 358 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 359 | actionID 359 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 360 | actionID 360 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 361 | actionID 361 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 362 | actionID 362 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 363 | actionID 363 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 364 | actionID 364 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 365 | actionID 365 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 366 | actionID 366 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 367 | actionID 367 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 368 | actionID 368 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 369 | actionID 369 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 370 | actionID 370 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 371 | actionID 371 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 372 | actionID 372 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 373 | actionID 373 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 374 | actionID 374 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 375 | actionID 375 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 376 | actionID 376 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 377 | actionID 377 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 378 | actionID 378 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 379 | actionID 379 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 380 | actionID 380 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 381 | actionID 381 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 382 | actionID 382 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 383 | actionID 383 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 384 | actionID 384 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 385 | actionID 385 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 386 | actionID 386 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 387 | actionID 387 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 388 | actionID 388 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 389 | actionID 389 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 390 | actionID 390 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 391 | actionID 391 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 392 | actionID 392 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 393 | actionID 393 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 394 | actionID 394 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 395 | actionID 395 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 396 | actionID 396 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 397 | actionID 397 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 398 | actionID 398 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 399 | actionID 399 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 400 | actionID 400 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 401 | actionID 401 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 402 | actionID 402 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 403 | actionID 403 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 404 | actionID 404 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 405 | actionID 405 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 406 | actionID 406 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 407 | actionID 407 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 408 | actionID 408 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 409 | actionID 409 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 410 | actionID 410 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 411 | actionID 411 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 412 | actionID 412 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 413 | actionID 413 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 414 | actionID 414 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 415 | actionID 415 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 416 | actionID 416 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 417 | actionID 417 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 418 | actionID 418 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 419 | actionID 419 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 420 | actionID 420 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 421 | actionID 421 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 422 | actionID 422 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 423 | actionID 423 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 424 | actionID 424 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 425 | actionID 425 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 426 | actionID 426 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 427 | actionID 427 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 428 | actionID 428 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 429 | actionID 429 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 430 | actionID 430 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 431 | actionID 431 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 432 | actionID 432 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 433 | actionID 433 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 434 | actionID 434 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 435 | actionID 435 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 436 | actionID 436 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 437 | actionID 437 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 438 | actionID 438 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 439 | actionID 439 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 440 | actionID 440 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 441 | actionID 441 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 442 | actionID 442 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 443 | actionID 443 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 444 | actionID 444 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 445 | actionID 445 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 446 | actionID 446 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 447 | actionID 447 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 448 | actionID 448 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 449 | actionID 449 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 450 | actionID 450 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 451 | actionID 451 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 452 | actionID 452 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 453 | actionID 453 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 454 | actionID 454 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 455 | actionID 455 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 456 | actionID 456 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 457 | actionID 457 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 458 | actionID 458 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 459 | actionID 459 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 460 | actionID 460 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 461 | actionID 461 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 462 | actionID 462 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 463 | actionID 463 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 464 | actionID 464 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 465 | actionID 465 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 466 | actionID 466 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 467 | actionID 467 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 468 | actionID 468 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 469 | actionID 469 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 470 | actionID 470 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 471 | actionID 471 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 472 | actionID 472 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 473 | actionID 473 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 474 | actionID 474 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 475 | actionID 475 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 476 | actionID 476 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 477 | actionID 477 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 478 | actionID 478 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 479 | actionID 479 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 480 | actionID 480 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 481 | actionID 481 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 482 | actionID 482 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 483 | actionID 483 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 484 | actionID 484 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 485 | actionID 485 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 486 | actionID 486 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 487 | actionID 487 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 488 | actionID 488 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 489 | actionID 489 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 490 | actionID 490 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 491 | actionID 491 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 492 | actionID 492 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 493 | actionID 493 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 494 | actionID 494 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 495 | actionID 495 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 496 | actionID 496 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 497 | actionID 497 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 498 | actionID 498 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 499 | actionID 499 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 500 | actionID 500 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 501 | actionID 501 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 502 | actionID 502 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 503 | actionID 503 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 504 | actionID 504 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 505 | actionID 505 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 506 | actionID 506 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 507 | actionID 507 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 508 | actionID 508 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 509 | actionID 509 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 510 | actionID 510 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 511 | actionID 511 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 512 | actionID 512 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 513 | actionID 513 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 514 | actionID 514 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 515 | actionID 515 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 516 | actionID 516 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 517 | actionID 517 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 518 | actionID 518 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 519 | actionID 519 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 520 | actionID 520 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 521 | actionID 521 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 522 | actionID 522 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 523 | actionID 523 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 524 | actionID 524 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 525 | actionID 525 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 526 | actionID 526 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 527 | actionID 527 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 528 | actionID 528 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 529 | actionID 529 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 530 | actionID 530 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 531 | actionID 531 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 532 | actionID 532 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 533 | actionID 533 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 534 | actionID 534 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 535 | actionID 535 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 536 | actionID 536 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 537 | actionID 537 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 538 | actionID 538 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 539 | actionID 539 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 540 | actionID 540 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 541 | actionID 541 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 542 | actionID 542 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 543 | actionID 543 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 544 | actionID 544 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 545 | actionID 545 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 546 | actionID 546 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 547 | actionID 547 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 548 | actionID 548 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 549 | actionID 549 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 550 | actionID 550 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 551 | actionID 551 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 552 | actionID 552 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 553 | actionID 553 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 554 | actionID 554 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 555 | actionID 555 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 556 | actionID 556 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 557 | actionID 557 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 558 | actionID 558 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 559 | actionID 559 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 560 | actionID 560 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 561 | actionID 561 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 562 | actionID 562 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 563 | actionID 563 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 564 | actionID 564 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 565 | actionID 565 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 566 | actionID 566 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 567 | actionID 567 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 568 | actionID 568 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 569 | actionID 569 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 570 | actionID 570 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 571 | actionID 571 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 572 | actionID 572 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 573 | actionID 573 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 574 | actionID 574 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 575 | actionID 575 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 576 | actionID 576 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 577 | actionID 577 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 578 | actionID 578 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 579 | actionID 579 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 580 | actionID 580 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 581 | actionID 581 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 582 | actionID 582 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 583 | actionID 583 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 584 | actionID 584 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 585 | actionID 585 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 586 | actionID 586 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 587 | actionID 587 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 588 | actionID 588 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 589 | actionID 589 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 590 | actionID 590 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 591 | actionID 591 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 592 | actionID 592 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 593 | actionID 593 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 594 | actionID 594 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 595 | actionID 595 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 596 | actionID 596 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 597 | actionID 597 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 598 | actionID 598 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 599 | actionID 599 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 600 | actionID 600 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 601 | actionID 601 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 602 | actionID 602 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 603 | actionID 603 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 604 | actionID 604 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 605 | actionID 605 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 606 | actionID 606 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 607 | actionID 607 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 608 | actionID 608 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 609 | actionID 609 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 610 | actionID 610 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 611 | actionID 611 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 612 | actionID 612 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 613 | actionID 613 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 614 | actionID 614 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 615 | actionID 615 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 616 | actionID 616 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 617 | actionID 617 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 618 | actionID 618 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 619 | actionID 619 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 620 | actionID 620 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 621 | actionID 621 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 622 | actionID 622 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 623 | actionID 623 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 624 | actionID 624 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 625 | actionID 625 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 626 | actionID 626 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 627 | actionID 627 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 628 | actionID 628 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 629 | actionID 629 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 630 | actionID 630 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 631 | actionID 631 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 632 | actionID 632 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 633 | actionID 633 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 634 | actionID 634 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 635 | actionID 635 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 636 | actionID 636 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 637 | actionID 637 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 638 | actionID 638 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 639 | actionID 639 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 640 | actionID 640 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |
| 641 | actionID 641 (unclassified) | 0 | `[0]` | ? | ? | ? | unknown | unknown | unknown | unknown | unknown |

Sufijo `?` = candidato estático derivado de Sec10; no es una medición
de startup/active/recovery en el motor. La matriz no infiere daño,
stun o cancelabilidad por tamaño, xflags o correlación estadística.
