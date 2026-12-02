# kofxi-match: auditoría de seguridad (pendiente de decisión del dueño)

Auditoría pequeña hecha el 2026-12-01 sobre el repositorio, el servidor de códigos de partida
(`src/index.js`) y la parte de red del cliente (`source/recomp/devices/kofxi_net_lobby.cpp`).
No es una auditoría completa. Lo que **no** se revisó está al final.

**Dueño del repo:** por favor, para cada hallazgo marca en la tabla final qué vas a hacer
(hacer / aceptar el riesgo / descartar) y, si quieres, una fecha.

## Lo que está bien

- No hay secretos en el repo ni en su historial: sin claves, tokens, `.env`, `.pem` ni `.dev.vars`.
- El servidor valida y limpia las entradas (`clean`, `cleanEndpoints`, `cleanEndpoints6`), limita el
  cuerpo a 2 KB (`MAX_BODY`) y responde en texto plano con `cache-control: no-store`.
- Los códigos y tokens salen de `crypto.getRandomValues`.
- `poll` y `close` exigen el token del anfitrión. Las salas se borran solas (60 s sin consultas del
  anfitrión; 120 s tras emparejar).
- `.gitignore` cubre `saves/`, `logs/`, `data/`, `config/extracted/`, ROMs y zips.
- `config/kofxi.toml` está versionado, pero el juego lo reescribe con datos personales (`net_name`,
  `net_address`). Cada clon debe marcarlo con `git update-index --skip-worktree config/kofxi.toml`,
  si no, un `git add -A` lo sube. Ver hallazgo 5.

## Hallazgos

### 1. Sin límite de peticiones (riesgo: medio-alto)
`/v1/host`, `/v1/join`, `/v1/poll` y `/v1/close` no tienen rate limiting. Cada código distinto crea
o toca un Durable Object (`idFromName`), también los intentos de `join` con códigos que no existen.
Un script puede agotar la cuota gratuita de Cloudflare (peticiones y almacenamiento de Durable
Objects) y dejar el servicio caído para todos, o generar costos si la cuenta es de pago.

Opciones: binding de Rate Limiting de Workers, regla de rate limiting en Cloudflare WAF por IP
(`cf-connecting-ip`), o un contador por IP en un Durable Object.

### 2. Los códigos se pueden probar por fuerza bruta (riesgo: medio)
El código tiene 32^6 (≈ 1.07 × 10^9) combinaciones y `/v1/join` no limita los intentos. Quien
acierte un código con sala abierta recibe las direcciones LAN, pública e IPv6 del anfitrión y su
nombre. Con pocas salas abiertas a la vez la probabilidad por intento es baja, pero sin límite de
intentos no hay nada que lo frene. El límite del hallazgo 1 lo cubre en parte. También se puede
aumentar la longitud del código o contar los `join` fallidos por IP.

### 3. Cualquiera con el código ve las direcciones del anfitrión (riesgo: bajo, por diseño)
El servidor entrega al invitado la IP pública y la LAN del anfitrión (necesario para la
perforación de NAT). Quien tenga el código puede entonces conectar sin que el anfitrión lo apruebe.
Decisión de diseño: aceptarlo o añadir una confirmación del anfitrión antes de dar sus datos.

### 4. La URL del servidor está en el código (riesgo: informativo)
`kDefaultMatchServer` apunta a `https://kofxi-match.kofxi.workers.dev`. Ya se puede cambiar con
`KOFXI_MATCH_SERVER` (`off` desactiva internet). Ocultarla no protege nada, porque el cliente la
necesita y se ve en el tráfico. La protección real es la de los hallazgos 1 y 2. Decidir si se
mantiene el valor por defecto (jugar sin configurar nada) o se exige la variable.

### 5. Datos personales en `config/kofxi.toml` (riesgo: bajo)
El juego guarda ahí `net_name` (nombre del equipo) y `net_address` (último código usado). Está
versionado en `main`; hoy el repo no contiene datos personales, pero es fácil subirlos por
accidente. Opciones: no versionar el archivo y entregar una plantilla (`kofxi.example.toml`),
o dejarlo así y documentar el `skip-worktree`.

### 6. Servidor sin límites de entrada por campo ni registro (riesgo: bajo)
No hay registro de abusos ni forma de bloquear una IP desde el propio código. Cloudflare WAF puede
hacerlo fuera del código.

## Sin revisar (posibles hallazgos pendientes)

- **Puerto UDP del anfitrión (7000 por defecto):** no se verificó si acepta a cualquier invitado
  que conozca la IP, ni si el apretón de manos autentica al invitado que hizo `join` por código.
- **Datos que el anfitrión envía al invitado:** `pack(raw)` en `kofxi_net_lobby.cpp` empaqueta los
  archivos de `saves/` (incluida la flash `console.bin`) y los manda. Falta confirmar que no incluyan
  nada sensible y que el invitado los valide antes de usarlos.
- **Análisis de paquetes UDP** (tamaños, fragmentos, desbordes) en `kofxi_net.cpp` y `kofxi_udp.cpp`.
- **Actualización automática** (`kofxi_update.cpp`): solo se miraron los prefijos de URL
  (`https://github.com/LetramChi/kofxi-port/releases/`). Falta revisar la verificación de la descarga.
  En macOS/Linux esa descarga no está implementada.
- La parte de `index.js` que maneja `join` y `close` dentro de la sala (líneas ~260-294) se leyó
  solo por encima.
- Dependencias de `package-lock.json` (`npm audit`) y de `third_party/`.

## Decisión del dueño

| # | Hallazgo | Decisión (hacer / aceptar / descartar) | Quién | Fecha |
|---|----------|----------------------------------------|-------|-------|
| 1 | Sin rate limiting | | | |
| 2 | Fuerza bruta de códigos | | | |
| 3 | Direcciones visibles con solo el código | | | |
| 4 | URL por defecto en el código | | | |
| 5 | Datos personales en `config/kofxi.toml` | | | |
| 6 | Sin registro ni bloqueo de abusos | | | |
| – | Revisar los puntos "Sin revisar" | | | |
