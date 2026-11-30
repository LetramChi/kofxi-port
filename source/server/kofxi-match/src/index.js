// kofxi-match: punto de encuentro para jugar KOF XI por internet sin VPN.
//
// El servidor no transporta la partida. Solo intercambia, a traves de un codigo corto,
// las direcciones con las que cada PC se ve a si mismo (red local) y desde internet (STUN).
// Despues los dos juegos se conectan directo por UDP (perforacion de NAT).
//
// Protocolo de texto: el cuerpo de las peticiones es application/x-www-form-urlencoded y
// las respuestas son lineas "clave=valor". Asi el cliente no necesita un parser JSON.
//
//   GET  /v1/ping                          -> ok=1, seen=<IP publica vista por HTTP>
//   POST /v1/host   name ver lan pub v6 nat -> code token ttl seen
//   GET  /v1/poll?code=&token=             -> state=waiting | state=matched + datos del invitado
//   POST /v1/join   code name ver lan pub v6 nat -> state=ok + datos del anfitrion | error=...
//   POST /v1/close  code token             -> ok=1
//
// Cada codigo vive en su propio Durable Object (MatchRoom). Si el anfitrion deja de
// consultar durante ROOM_TTL_MS, la sala se borra sola.

const PROTO = "1";
const CODE_ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // sin 0/O ni 1/I
const CODE_LEN = 6;
const ROOM_TTL_MS = 60_000;      // sin consultas del anfitrion durante este tiempo: sala cerrada
const MATCHED_KEEP_MS = 120_000; // tras emparejar, la sala se conserva para reintentos
const MAX_BODY = 2048;

// ---------------------------------------------------------------------------------------
// Utilidades

function text(lines, status = 200) {
  const body = Object.entries(lines)
    .filter(([, v]) => v !== undefined && v !== null)
    .map(([k, v]) => `${k}=${v}`)
    .join("\n") + "\n";
  return new Response(body, {
    status,
    headers: { "content-type": "text/plain; charset=utf-8", "cache-control": "no-store" },
  });
}

const err = (code, status = 400) => text({ error: code }, status);

function clientIp(request) {
  return request.headers.get("cf-connecting-ip") || "";
}

function normCode(raw) {
  const c = String(raw || "").toUpperCase().replace(/[^A-Z0-9]/g, "");
  if (c.length !== CODE_LEN) return "";
  for (const ch of c) if (!CODE_ALPHABET.includes(ch)) return "";
  return c;
}

function newCode() {
  const bytes = new Uint8Array(CODE_LEN);
  crypto.getRandomValues(bytes);
  let s = "";
  for (const b of bytes) s += CODE_ALPHABET[b & 31];
  return s;
}

function newToken() {
  const bytes = new Uint8Array(16);
  crypto.getRandomValues(bytes);
  return [...bytes].map((b) => b.toString(16).padStart(2, "0")).join("");
}

// Valores que se reenvian al otro jugador: se limpian para que no rompan el formato de lineas.
function clean(v, max) {
  return String(v || "").replace(/[\r\n=]/g, " ").trim().slice(0, max);
}

// "ip:port,ip:port" con IPv4. Se descartan entradas mal formadas.
function cleanEndpoints(v, maxCount) {
  const out = [];
  for (const part of String(v || "").split(",")) {
    const m = /^(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3}):(\d{1,5})$/.exec(part.trim());
    if (!m) continue;
    const octets = m.slice(1, 5).map(Number);
    const port = Number(m[5]);
    if (octets.some((o) => o > 255) || port < 1 || port > 65535) continue;
    out.push(`${octets.join(".")}:${port}`);
    if (out.length >= maxCount) break;
  }
  return out.join(",");
}

// "[v6]:port,[v6]:port" con IPv6 (solo hexadecimal y ':'; el cliente valida el resto).
function cleanEndpoints6(v, maxCount) {
  const out = [];
  for (const part of String(v || "").split(",")) {
    const m = /^\[([0-9a-fA-F:]{2,39})\]:(\d{1,5})$/.exec(part.trim());
    if (!m) continue;
    const port = Number(m[2]);
    if (port < 1 || port > 65535 || !m[1].includes(":")) continue;
    out.push(`[${m[1].toLowerCase()}]:${port}`);
    if (out.length >= maxCount) break;
  }
  return out.join(",");
}

function peerInfo(form, seen) {
  return {
    name: clean(form.get("name"), 24) || "PLAYER",
    ver: clean(form.get("ver"), 64),
    lan: cleanEndpoints(form.get("lan"), 4),
    pub: cleanEndpoints(form.get("pub"), 2),
    v6: cleanEndpoints6(form.get("v6"), 2),
    nat: clean(form.get("nat"), 16) || "unknown",
    seen: clean(seen, 45),
  };
}

async function readForm(request) {
  const len = Number(request.headers.get("content-length") || "0");
  if (len > MAX_BODY) return null;
  const body = await request.text();
  if (body.length > MAX_BODY) return null;
  return new URLSearchParams(body);
}

function room(env, code) {
  return env.ROOMS.get(env.ROOMS.idFromName(code));
}

// ---------------------------------------------------------------------------------------
// Worker de entrada: valida y reparte cada peticion a la sala de su codigo.

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    const seen = clientIp(request);

    if (url.pathname === "/v1/ping" && request.method === "GET") {
      return text({ ok: 1, proto: PROTO, seen });
    }

    if (url.pathname === "/v1/host" && request.method === "POST") {
      const form = await readForm(request);
      if (!form) return err("too_large", 413);
      const info = peerInfo(form, seen);
      if (!info.ver) return err("bad_request");
      // Codigo nuevo; si por azar ya estuviera en uso, se prueba otro.
      for (let attempt = 0; attempt < 5; attempt++) {
        const code = newCode();
        const token = newToken();
        const res = await room(env, code).fetch("https://room/create", {
          method: "POST",
          body: JSON.stringify({ code, token, host: info }),
        });
        if (res.status === 409) continue;
        if (!res.ok) return err("server", 500);
        return text({ code, token, ttl: ROOM_TTL_MS / 1000, seen, proto: PROTO });
      }
      return err("busy", 503);
    }

    if (url.pathname === "/v1/poll" && request.method === "GET") {
      const code = normCode(url.searchParams.get("code"));
      const token = url.searchParams.get("token") || "";
      if (!code || !token) return err("bad_request");
      return room(env, code).fetch("https://room/poll", {
        method: "POST",
        body: JSON.stringify({ token }),
      });
    }

    if (url.pathname === "/v1/join" && request.method === "POST") {
      const form = await readForm(request);
      if (!form) return err("too_large", 413);
      const code = normCode(form.get("code"));
      if (!code) return err("not_found", 404);
      const info = peerInfo(form, seen);
      if (!info.ver) return err("bad_request");
      return room(env, code).fetch("https://room/join", {
        method: "POST",
        body: JSON.stringify({ guest: info }),
      });
    }

    if (url.pathname === "/v1/close" && request.method === "POST") {
      const form = await readForm(request);
      if (!form) return err("too_large", 413);
      const code = normCode(form.get("code"));
      const token = form.get("token") || "";
      if (!code || !token) return err("bad_request");
      return room(env, code).fetch("https://room/close", {
        method: "POST",
        body: JSON.stringify({ token }),
      });
    }

    if (url.pathname === "/" && request.method === "GET") {
      return new Response("kofxi-match\n", { headers: { "content-type": "text/plain" } });
    }
    return err("not_found", 404);
  },
};

// ---------------------------------------------------------------------------------------
// Sala: un Durable Object por codigo.

export class MatchRoom {
  constructor(ctx) {
    this.ctx = ctx;
    this.state = null; // { code, token, host, guest, matchedAt, lastPoll }
    this.loaded = false;
  }

  async load() {
    if (!this.loaded) {
      this.state = (await this.ctx.storage.get("state")) || null;
      this.loaded = true;
    }
    return this.state;
  }

  async save() {
    await this.ctx.storage.put("state", this.state);
  }

  async wipe() {
    this.state = null;
    await this.ctx.storage.deleteAll();
    await this.ctx.storage.deleteAlarm();
  }

  expired(s, now) {
    if (!s) return true;
    if (s.matchedAt) return now - s.matchedAt > MATCHED_KEEP_MS;
    return now - s.lastPoll > ROOM_TTL_MS;
  }

  async fetch(request) {
    const path = new URL(request.url).pathname;
    const msg = await request.json();
    const now = Date.now();
    let s = await this.load();
    if (s && this.expired(s, now)) {
      await this.wipe();
      s = null;
    }

    if (path === "/create") {
      if (s) return new Response("taken", { status: 409 });
      this.state = { code: msg.code, token: msg.token, host: msg.host, guest: null, matchedAt: 0, lastPoll: now };
      await this.save();
      await this.ctx.storage.setAlarm(now + ROOM_TTL_MS + 5_000);
      return new Response("ok");
    }

    if (path === "/poll") {
      if (!s) return err("expired", 410);
      if (msg.token !== s.token) return err("forbidden", 403);
      s.lastPoll = now;
      await this.save();
      if (!s.guest) return text({ state: "waiting", ttl: ROOM_TTL_MS / 1000 });
      const g = s.guest;
      return text({ state: "matched", name: g.name, ver: g.ver, lan: g.lan, pub: g.pub, v6: g.v6, nat: g.nat, seen: g.seen });
    }

    if (path === "/join") {
      if (!s) return err("not_found", 404);
      const g = msg.guest;
      if (g.ver !== s.host.ver) return text({ error: "version", ver: s.host.ver }, 409);
      // Un segundo invitado solo puede entrar si es el mismo (reintento desde la misma IP).
      if (s.guest && s.guest.seen !== g.seen) return err("busy", 409);
      s.guest = g;
      if (!s.matchedAt) s.matchedAt = now;
      await this.save();
      await this.ctx.storage.setAlarm(now + MATCHED_KEEP_MS + 5_000);
      const h = s.host;
      return text({ state: "ok", name: h.name, ver: h.ver, lan: h.lan, pub: h.pub, v6: h.v6, nat: h.nat, seen: h.seen });
    }

    if (path === "/close") {
      if (s && msg.token === s.token) await this.wipe();
      return text({ ok: 1 });
    }

    return err("not_found", 404);
  }

  async alarm() {
    const s = await this.load();
    const now = Date.now();
    if (!s || this.expired(s, now)) {
      await this.wipe();
      return;
    }
    // Sigue viva: revisar de nuevo cuando venza.
    const due = s.matchedAt ? s.matchedAt + MATCHED_KEEP_MS : s.lastPoll + ROOM_TTL_MS;
    await this.ctx.storage.setAlarm(due + 5_000);
  }
}
