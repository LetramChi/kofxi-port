#!/usr/bin/env python3
"""Reusable persistent-connection GDB-remote client (mismo protocolo que
gdb_poll_offsets.py / memtool.py, pero como modulo importable)."""
import os
import socket

HOST = os.environ.get("KOFXI_GDB_HOST", "127.0.0.1")
PORT = int(os.environ.get("KOFXI_GDB_PORT", "3263"))


def checksum(data):
    return format(sum(data) & 0xFF, "02x")


class GdbClient:
    def __init__(self, host=None, port=None):
        self.s = socket.create_connection((host or HOST, port or PORT), timeout=5)
        self._drain()

    def _drain(self):
        self.s.settimeout(0.2)
        try:
            self._read_reply()
        except socket.timeout:
            pass
        self.s.settimeout(5)

    def _send(self, data: bytes):
        self.s.sendall(b"$" + data + b"#" + checksum(data).encode())

    def _read_reply(self, timeout=5.0):
        self.s.settimeout(timeout)
        buf = b""
        while b"#" not in buf:
            chunk = self.s.recv(1 << 20)
            if not chunk:
                break
            buf += chunk
        while buf[:1] in (b"+", b"-"):
            buf = buf[1:]
        if buf[:1] != b"$":
            return buf
        end = buf.index(b"#")
        payload = buf[1:end]
        self.s.sendall(b"+")
        return payload

    def interrupt(self):
        self.s.sendall(b"\x03")
        try:
            self._read_reply(timeout=2.0)
        except socket.timeout:
            pass

    def cont(self):
        self._send(b"c")

    def request_frame_stop(self):
        """Arm one opt-in VBlank stop and resume the emulator."""
        self._send(b"QKofxiFrame")
        reply = self._read_reply().decode(errors="replace")
        if reply != "OK":
            raise RuntimeError(f"request_frame_stop fallo: {reply!r}")

    def step(self, timeout=5.0):
        """Single-step una instruccion ('s'). Sincronico (a diferencia de
        cont()) - devuelve el stop-reply directamente. Util para pasar por
        encima de una instruccion que dispara un watch sin que se re-dispare
        para siempre (el read nunca se completa dentro de un watch hit, asi
        que el PC no avanza solo con cont())."""
        self._send(b"s")
        return self._read_reply(timeout=timeout).decode(errors="replace")

    def insert_breakpoint(self, addr):
        """Breakpoint de software real (tipo 0, ya soportado nativo por
        flycast-gdb sin parche - parchea la instruccion con trapa)."""
        self._send(f"Z0,{addr:x},2".encode())
        reply = self._read_reply().decode(errors="replace")
        if reply != "OK":
            raise RuntimeError(f"insert_breakpoint fallo: {reply!r}")

    def remove_breakpoint(self, addr):
        self._send(f"z0,{addr:x},2".encode())
        reply = self._read_reply().decode(errors="replace")
        if reply != "OK":
            raise RuntimeError(f"remove_breakpoint fallo: {reply!r}")

    def insert_exec_breakpoint(self, addr):
        """Logical execution breakpoint (Z1) in the patched local Flycast.

        Unlike Z0, this does not patch guest memory.  The interpreter compares
        the current physical SH-4 PC before opcode fetch, so it also works for
        read-only Atomiswave BIOS flash and all P0/P1/P2 aliases.
        """
        self._send(f"Z1,{addr:x},2".encode())
        reply = self._read_reply().decode(errors="replace")
        if reply != "OK":
            raise RuntimeError(f"insert_exec_breakpoint fallo: {reply!r}")

    def remove_exec_breakpoint(self, addr):
        self._send(f"z1,{addr:x},2".encode())
        reply = self._read_reply().decode(errors="replace")
        if reply != "OK":
            raise RuntimeError(f"remove_exec_breakpoint fallo: {reply!r}")

    def wait_stop(self, timeout=30.0):
        """Bloquea esperando la PROXIMA notificacion async del server (el
        stop-reply que debugTrap() posta solo, sin que el cliente mande 'c'
        de nuevo). Usar despues de un cont() ya emitido."""
        return self._read_reply(timeout=timeout).decode(errors="replace")

    def cont_and_wait(self, timeout=30.0):
        """Como cont(), pero bloquea hasta la proxima notificacion de stop
        (breakpoint/watchpoint/exception) y la devuelve ('Sxx' = senal en hex)."""
        self._send(b"c")
        return self._read_reply(timeout=timeout).decode(errors="replace")

    def insert_read_watch(self, addr, length, pc_filter=None):
        """Arma un watchpoint de lectura (tipo 3 = BP_TYPE_READ_WATCHPOINT,
        requiere el parche de kofxi_aw_modding en debug_agent.h/sh4_mem.cpp -
        el flycast-gdb stock no lo soporta). length es 1 digito DECIMAL
        (limitacion del sscanf del server), asi que solo 1/2/4/etc de un solo
        digito - suficiente para watches de 1/2/4 bytes. ``pc_filter`` es una
        extension local opcional: el watch solo dispara cuando Sh4cntx.pc
        coincide, evitando miles de stops de otros lectores del mismo dato."""
        packet = f"Z3,{addr:x},{length}"
        if pc_filter is not None:
            packet += f",{pc_filter:x}"
        self._send(packet.encode())
        reply = self._read_reply().decode(errors="replace")
        if reply != "OK":
            raise RuntimeError(f"insert_read_watch fallo: {reply!r}")

    def remove_read_watch(self, addr, length):
        self._send(f"z3,{addr:x},{length}".encode())
        reply = self._read_reply().decode(errors="replace")
        if reply != "OK":
            raise RuntimeError(f"remove_read_watch fallo: {reply!r}")

    def insert_write_watch(self, addr, length):
        """Arma un watchpoint de escritura GDB (tipo 2)."""
        self._send(f"Z2,{addr:x},{length}".encode())
        reply = self._read_reply().decode(errors="replace")
        if reply != "OK":
            raise RuntimeError(f"insert_write_watch fallo: {reply!r}")

    def remove_write_watch(self, addr, length):
        """Retira un watchpoint de escritura GDB (tipo 2)."""
        self._send(f"z2,{addr:x},{length}".encode())
        reply = self._read_reply().decode(errors="replace")
        if reply != "OK":
            raise RuntimeError(f"remove_write_watch fallo: {reply!r}")

    def monitor(self, cmd: str) -> str:
        """Manda un comando custom via 'qRcmd,' (equivalente a 'monitor <cmd>'
        en un cliente gdb real). Soporta 'reset', 'soft-reset' (parche
        kofxi_aw_modding: llama a emu.requestReset() sin pasar por el
        restart() que deadlockea) y 'stack'."""
        packet = "qRcmd," + cmd.encode().hex()
        self._send(packet.encode())
        return self._read_reply().decode(errors="replace")

    def read_regs(self):
        """Lee todos los registros via 'g' y devuelve la lista de u32 (mismo
        orden que Sh4RegList en debug_agent.h: r0..r15, luego pc=indice 16,
        pr, gbr, vbr, mach, macl, sr, fpul, fpscr, fr0..fr15, ssr, spc, ...)."""
        self._send(b"g")
        payload = self._read_reply().decode()
        raw = bytes.fromhex(payload)
        n = len(raw) // 4
        import struct as _struct
        return list(_struct.unpack(f"<{n}I", raw[:n * 4]))

    def read_pc(self):
        """PC actual = registro indice 16 (reg_nextpc) de Sh4RegList."""
        return self.read_regs()[16]

    def read_mem(self, addr, length):
        self._send(f"m{addr:x},{length:x}".encode())
        payload = self._read_reply()
        return bytes.fromhex(payload.decode())

    def write_mem(self, addr, data: bytes):
        hexdata = data.hex()
        self._send(f"M{addr:x},{len(data):x}:{hexdata}".encode())
        return self._read_reply()

    def close(self):
        self.s.close()
