# kofxi-match

Servidor de encuentro para jugar por internet sin VPN. Corre gratis en Cloudflare Workers.
No transporta la partida: solo intercambia, con un código de 6 letras, las direcciones de los
dos PCs para que se conecten directo.

## Publicar (una sola vez)

1. Instala **Node.js LTS** desde https://nodejs.org.
2. Abre **publicar.cmd**. Se abrirá el navegador para entrar a tu cuenta de Cloudflare: pulsa **Allow**.
3. Si pregunta por un subdominio de workers.dev, escribe un nombre corto.
4. Al final aparece la dirección del servidor, por ejemplo `https://kofxi-match.nombre.workers.dev`.

Para actualizarlo después, basta con abrir de nuevo **publicar.cmd**.

## Protocolo

Peticiones `application/x-www-form-urlencoded`, respuestas en líneas `clave=valor`.

| Ruta | Datos | Respuesta |
|---|---|---|
| `GET /v1/ping` | | `ok`, `proto`, `seen` (IP pública vista por HTTP) |
| `POST /v1/host` | `name ver lan pub v6 nat` | `code token ttl seen proto` |
| `GET /v1/poll` | `code token` | `state=waiting` o `state=matched` con los datos del invitado |
| `POST /v1/join` | `code name ver lan pub v6 nat` | `state=ok` con los datos del anfitrión, o `error=not_found/version/busy` |
| `POST /v1/close` | `code token` | `ok=1` |
| `GET /v1/poll` con `live=1` | `code token` | durante la partida: `state=live`, `watchers=N` y `w0=id\|nombre\|lan\|pub\|v6` ... |
| `POST /v1/watch` | `code name ver lan pub v6 nat` | `state=ok` con los datos del anfitrión, o `error=not_found/not_started/version/busy` |

`lan` y `pub` son listas `ip:puerto` y `v6` una lista `[ipv6]:puerto`, separadas por comas. Si el anfitrión deja de consultar
durante 60 s, la sala se borra; tras emparejar se conserva 2 minutos para reintentos.

Espectadores (9.9.2): el juego del anfitrión sigue consultando con `live=1` mientras dura la partida.
Así la sala queda "en vivo" (ya no acepta otro invitado) y cada `/v1/watch` deja anotado al espectador
30 s; el anfitrión recibe la lista en su siguiente consulta y le abre paso. Al terminar la partida el
anfitrión cierra la sala y el código deja de servir.

## Probar en el PC

`npm install` y luego `npx wrangler dev`: el servidor queda en http://127.0.0.1:8787.
