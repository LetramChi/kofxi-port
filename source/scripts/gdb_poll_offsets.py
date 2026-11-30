#!/usr/bin/env python3
"""
Poller v2: UNA sola conexion persistente. Pausa con el byte crudo de
interrupt (0x03), lee todo en un solo paquete 'm', reanuda con 'c'
(sin esperar reply, ya que no llega hasta el proximo stop), duerme, repite.
Evita el connect-storm de la v1 que dejaba el emu casi congelado.
"""
import socket
import struct
import sys
import time

HOST, PORT = "127.0.0.1", 3263
DURATION_S = float(sys.argv[2]) if len(sys.argv) > 2 else 20.0
POLL_SLEEP = 0.15


def checksum(data):
    return format(sum(data) & 0xFF, "02x")


def send_packet(sock, data):
    sock.sendall(b"$" + data + b"#" + checksum(data).encode())


def read_reply(sock, timeout=5.0):
    sock.settimeout(timeout)
    buf = b""
    while b"#" not in buf:
        chunk = sock.recv(4096)
        if not chunk:
            break
        buf += chunk
    while buf[:1] in (b"+", b"-"):
        buf = buf[1:]
    if buf[:1] != b"$":
        return buf
    end = buf.index(b"#")
    payload = buf[1:end]
    sock.sendall(b"+")
    return payload


OPPONENT_BASE = int(sys.argv[3], 16) if len(sys.argv) > 3 else None


def main():
    base = int(sys.argv[1], 16)
    s = socket.create_connection((HOST, PORT), timeout=5)
    # drain the initial unsolicited stop notification from connecting
    try:
        s.settimeout(1.0)
        read_reply(s, timeout=1.0)
    except socket.timeout:
        pass

    print(f"polling base={base:#x} for {DURATION_S}s (1 persistent connection)")
    last_key = None
    t_end = time.time() + DURATION_S
    n = 0
    with open("/tmp/offset_log.tsv", "a") as logf:
        while time.time() < t_end:
            # interrupt (pause)
            s.sendall(b"\x03")
            try:
                read_reply(s, timeout=2.0)
            except socket.timeout:
                print("WARN: no stop-reply after interrupt, continuing anyway")

            # single combined read: 0xEC (actionID) .. 0x2AC (spriteOffsetY end) = 0x1C0 bytes
            send_packet(s, f"m{base+0xEC:x},1c0".encode())
            payload = read_reply(s)
            try:
                data = bytes.fromhex(payload.decode())
            except ValueError:
                print(f"WARN: bad payload {payload!r}")
                data = b""

            self_x = None
            opp_x = None
            if len(data) >= 0x1C0:
                action_id = struct.unpack_from("<H", data, 0)[0]
                # BUG (encontrado 2026-08-22): esto leia un solo byte, pero
                # +0x2A4 es u16 (formato_UNI_animaciones.md SS5) - truncaba
                # cualquier frame_id > 255, corrompiendo la correlacion para
                # movidas que usan animaciones con frame_id alto (ej. accion
                # 160/animID 116, frame_id 284-293 -> se leia como 28-37).
                anim_idx = struct.unpack_from("<H", data, 0x2A4 - 0xEC)[0]
                off_x, off_y = struct.unpack_from("<hh", data, 0x2A8 - 0xEC)
                frame_timer = struct.unpack_from("<H", data, 0x29C - 0xEC)[0]

                # posicion X propia (mismo cluster que +0x000, pero +0x03C
                # cae dentro de esta misma ventana ya leida: 0x3C-0xEC=-0xB0, negativo -> no
                # incluido; se lee aparte, barato, misma conexion.
                send_packet(s, f"m{base:x},2".encode())
                self_x = struct.unpack_from("<H", bytes.fromhex(read_reply(s).decode()), 0)[0]

                facing_left = None
                if OPPONENT_BASE is not None:
                    send_packet(s, f"m{OPPONENT_BASE:x},2".encode())
                    opp_x = struct.unpack_from("<H", bytes.fromhex(read_reply(s).decode()), 0)[0]
                    facing_left = self_x > opp_x

                key = (action_id, anim_idx, facing_left)
                if key != last_key:
                    n += 1
                    line = f"{time.time():.3f}\taction={action_id}\tanimIdx={anim_idx}\toffX={off_x}\toffY={off_y}\tframeTimer={frame_timer}\tselfX={self_x}\toppX={opp_x}\tfacingLeft={facing_left}"
                    print(line)
                    logf.write(line + "\n")
                    logf.flush()
                    last_key = key

            # resume
            send_packet(s, b"c")
            time.sleep(POLL_SLEEP)
    s.close()
    print(f"done, {n} distinct samples logged to /tmp/offset_log.tsv")


if __name__ == "__main__":
    main()
