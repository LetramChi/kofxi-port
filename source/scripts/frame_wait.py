#!/usr/bin/env python3
"""Espera por frames REALES de juego en vez de wall-clock de Python.

Reemplaza el intento anterior basado en polling de `player+0x29C` (SS12.4
del plan de debugging - descartado, el campo no se comportaba como
documentado y dio resultados contradictorios entre mediciones limpias).

Este mecanismo es distinto: usa un hook agregado directamente en Flycast
(`core/hw/pvr/spg.cpp`, `debugger::requestFrame()`/`debugFrame()` en
`core/debug/gdb_server.*` + `core/debug/debug_agent.h`, patch propio de
kofxi_aw_modding) que dispara una notificacion de stop de GDB (SIGTRAP)
exactamente en el momento en que el emulador levanta la interrupcion real
de VBlank-in (`asic_RaiseInterrupt(holly_SCANINT1)` en spg.cpp), disparada
por el scheduler determinístico del SH4 (`sh4_sched_tick`), no por reloj
de pared. Cada `request_frame_stop()` + `wait_stop()` = exactamente 1 evento de VBlank-in real,
sin importar que tan lento corra el interprete en ese momento.

Desde 2026-08-25 el hook es opt-in: conectar GDB ya no pausa el emulador
en cada VBlank. Esto evita que watchpoints y capturas de RAM confundan una
parada de frame con un hit y permite que el juego siga corriendo normalmente.

Validado 2026-08-23: 20 stops consecutivos dieron 'S05' cada vez, sin
fallos; el conteo de stops entre dos cambios del timer de ronda
(`0x8C131E2C`, decrementa de forma estable pero su cadencia exacta en
"segundos reales" no se determino) fue estable (183, 182) entre dos
ventanas - la métrica es determinística y no depende del reloj de pared,
a diferencia de +0x29C. La correspondencia exacta hook-fire -> frame
visual de 60Hz NO esta calibrada (podría no ser 1:1) - para timing de
motion inputs (dash, etc.) tratar N stops como "N unidades discretas de
tiempo de juego real", calibrando el rango que funciona empíricamente en
vez de asumir que N stops == N frames visuales.

Requiere el flycast-gdb parcheado (`/home/tortita/flycast-debugger/flycast-gdb`,
recompilado desde `/home/tortita/Coding/flycast` con el hook de VBlank).
"""


def wait_frames(client, n_frames, timeout=10.0):
    """Bloquea hasta contar n_frames eventos reales de VBlank-in.
    Cada iteracion arma exactamente un stop futuro y reanuda el emulador;
    no requiere un client.cont() previo."""
    for i in range(n_frames):
        client.request_frame_stop()
        reply = client.wait_stop(timeout=timeout)
        if not reply.startswith("S"):
            raise RuntimeError(f"parada inesperada en frame {i}/{n_frames}: {reply!r}")
    return n_frames
