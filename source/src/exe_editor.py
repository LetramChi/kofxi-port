#!/usr/bin/env python3
"""
KOFXI Executable Editor (exe_editor.py)

Herramienta para inspeccionar y modificar el ejecutable desencriptado
(EPR flash / FMEM1) de King of Fighters XI para Atomiswave.

Permite modificar:
- Cabecera del boot (título, publisher, fecha, gamePC, testPC)
- Strings de todos los menús del Test Mode
- Colores RGBA de los registros de menú
- Configuración del Time Release Settings (tipo y personajes)
- Opciones de debug
- Ajustes de GAME SETTINGS, SYSTEM SETTINGS, etc.

Uso:
    python3 src/exe_editor.py <archivo> info
    python3 src/exe_editor.py <archivo> strings [--menu MENU]
    python3 src/exe_editor.py <archivo> set-string <offset_hex> "NUEVO TEXTO"
    python3 src/exe_editor.py <archivo> header
    python3 src/exe_editor.py <archivo> set-header <campo> <valor>
    python3 src/exe_editor.py <archivo> colors
    python3 src/exe_editor.py <archivo> set-color <offset_hex> <RRGGBBAA>
    python3 src/exe_editor.py <archivo> time-release
    python3 src/exe_editor.py <archivo> set-release-type <0-5>
    python3 src/exe_editor.py <archivo> debug
    python3 src/exe_editor.py <archivo> dump <offset_hex> [longitud]
    python3 src/exe_editor.py <archivo> patch <offset_hex> <hex_bytes>
"""

import argparse
import os
import shutil
import struct
import sys
from dataclasses import dataclass, field
from typing import List, Optional, Tuple


# ---------------------------------------------------------------------------
# Constantes: Offsets dentro del ejecutable desencriptado
# ---------------------------------------------------------------------------

# Cabecera Atomiswave Boot
HEADER_SYSTEM_ID  = (0x00, 16)   # "SYSTEM_X_APP    "
HEADER_PUBLISHER  = (0x10, 16)   # "SNK-PLAYMORE    "
HEADER_PADDING    = (0x20, 16)   # espacios
HEADER_GAME_TITLE = (0x30, 32)   # "THE KING OF FIGHTERS XI         "
HEADER_BUILD_DATE = (0x50, 8)    # "20051025"
HEADER_MPR_OFFSET = 0x58         # u32 LE  MPR offset
HEADER_RESERVED   = 0x5C         # u32 LE  0xFFFFFFFF
HEADER_LOAD_OFF   = 0x60         # u32 LE  program load offset
HEADER_GAME_PC    = 0x64         # u32 LE  game entry point
HEADER_PROG_SIZE  = 0x68         # u32 LE  program size
HEADER_TEST_PC    = 0x6C         # u32 LE  test mode entry point

SH4_RAM_BASE = 0x8C000000


# ---------------------------------------------------------------------------
# Definición de strings de cada menú
# ---------------------------------------------------------------------------

@dataclass
class MenuString:
    """Un string dentro del ejecutable con su offset y tamaño de slot."""
    offset: int
    slot_size: int       # tamaño total del slot (string + null + padding)
    original: str        # contenido original
    label: str = ""      # descripción legible


@dataclass
class MenuDef:
    """Definición de un menú con todos sus strings."""
    name: str
    description: str
    strings: List[MenuString] = field(default_factory=list)


@dataclass
class ColorRecord:
    """Un registro de color RGBA en la configuración de menú."""
    offset: int
    r: int
    g: int
    b: int
    a: int
    row: int
    col: int
    context: str = ""


# ---------------------------------------------------------------------------
# Personajes ocultos — Parche de código SH-4
# ---------------------------------------------------------------------------
# El juego controla los personajes ocultos (PS) con 3 capas:
#
# 1. Gate de time-release (0x07119C): La función en 0x07114C lee un contador
#    de desbloqueo desde RAM (vía 0x8C0BC664) que indica cuántos personajes
#    PS han sido liberados por el time-release. Si ps_index >= count, el
#    personaje NO aparece en la grilla de selección.
#    Parche: mov #N,R0 donde N = cantidad de personajes a desbloquear (5 u 8).
#
# 2. Función de validación (0x06C954): Cuando el jugador selecciona un PS,
#    esta función verifica si la selección es válida usando checks de BRAM,
#    flags de estado, etc. Retorna 0 (rechazado) o 1 (aceptado).
#    Parche: retorna 1 siempre.
#
# 3. Función de disponibilidad (0x06EF94): Retorna un byte con flags de
#    disponibilidad de personajes PS (0=no disponible, >0=disponible).
#    Parche: retorna 0xFF (todos disponibles).
#
# NOTA: El enfoque anterior (bt→nop en clusters de input) era incorrecto —
# esos clusters (0x06B0B6 y 0x06C786) son código de procesamiento de
# joystick/botones (P1 y P2). Parchearlos rompe el joystick.

# Cada entrada: (offset, tamaño_en_words, original_words, patched_words, nombre)
_UNLOCK_PATCHES = [
    # Capa 1: Gate de time-release
    # Original: mov.w @R0,R0  (lee contador de chars desbloqueados desde RAM)
    # Patched:  mov #5,R0     (fuerza contador a 5 = primeros 5 personajes)
    # Cambiar 0xE005→0xE008 para los 8 personajes una vez verificado
    (0x07119C, 1, (0x6001,), (0xE005,),
     "Gate time-release (5 PS)"),
    # Capa 2: Función de validación de selección de personajes PS
    # Original: sts.l PR,@-R15; add #-16,R15; mov.l R4,@(0xC,R15)
    # Patched:  mov #1,R0; rts; nop
    (0x06C954, 3, (0x4F22, 0x7FF0, 0x1F43), (0xE001, 0x000B, 0x0009),
     "Validación de selección PS"),
    # Capa 3: Función de disponibilidad de personajes PS
    # Original: sts.l PR,@-R15; add #-20,R15; mov R15,R3
    # Patched:  mov #-1,R0; rts; nop  (extu.b → 0xFF = todos disponibles)
    (0x06EF94, 3, (0x4F22, 0x7FEC, 0x63F3), (0xE0FF, 0x000B, 0x0009),
     "Disponibilidad de personajes PS"),
]

# Parches antiguos incorrectos (input processing) — solo para revertir
# Cada entrada: (bt_offset, original_bt_instruction)
_OLD_BROKEN_PATCHES = [
    (0x06B0B8, 0x8902), (0x06B0C4, 0x8902), (0x06B0D0, 0x8902),
    (0x06B0DC, 0x8902), (0x06B0E8, 0x8903), (0x06B0F6, 0x8903),
    (0x06B104, 0x890C), (0x06B124, 0x8903),
    (0x06C788, 0x8902), (0x06C794, 0x8902), (0x06C7A0, 0x8902),
    (0x06C7AC, 0x8902), (0x06C7B8, 0x8903), (0x06C7C6, 0x8903),
    (0x06C7D4, 0x890C), (0x06C7F4, 0x8903),
]

SH4_NOP = 0x0009


# Definición estática de todos los menús y sus strings
# (generada a partir del análisis del ejecutable)

def _build_menu_defs() -> dict:
    """Construye las definiciones de menú a partir de los offsets conocidos."""
    menus = {}

    # --- GAME SETTINGS Página 1 ---
    menus['game_settings_p1'] = MenuDef(
        name="GAME SETTINGS (Página 1)",
        description="Opciones de juego - primera página",
        strings=[
            MenuString(0x0FFD60, 16, "GAME SETTINGS ", "Título"),
            MenuString(0x0FFD70, 16, ">NEXT PAGE    ", "Siguiente página"),
            MenuString(0x0FFD80, 16, "PLAY TIME     ", "Tiempo de juego"),
            MenuString(0x0FFD90, 16, "HOW TO PLAY   ", "Cómo jugar"),
            MenuString(0x0FFDA0, 16, "DIFFICULTY    ", "Dificultad"),
            MenuString(0x0FFDB0, 16, "VERSUS LIMIT  ", "Límite versus"),
            MenuString(0x0FFDC0, 16, "CONTINUE      ", "Continuar"),
            MenuString(0x0FFDD0, 16, "CONT.SERVICE  ", "Servicio continuo"),
            MenuString(0x0FFDE0, 16, "BLOOD         ", "Sangre"),
            MenuString(0x0FFDF0, 16, "SAVE&EXIT     ", "Guardar y salir"),
        ],
    )

    # --- GAME SETTINGS valores (compartidos P1 y P2) ---
    menus['game_settings_values'] = MenuDef(
        name="GAME SETTINGS Valores",
        description="Valores posibles para opciones de GAME SETTINGS (ambas páginas)",
        strings=[
            MenuString(0x0FFE00,  8, "SLOW",        "PLAY TIME: Lento"),
            MenuString(0x0FFE08, 12, "LITTLE SLOW", "PLAY TIME: Poco lento"),
            MenuString(0x0FFE14,  8, "NORMAL",      "PLAY TIME: Normal"),
            MenuString(0x0FFE1C, 12, "LITTLE FAST", "PLAY TIME: Poco rápido"),
            MenuString(0x0FFE28,  8, "FAST",        "PLAY TIME: Rápido"),
            MenuString(0x0FFE30,  4, "OFF",         "Compartido: HOW TO PLAY/CONTINUE/CONT.SERVICE/BLOOD/FLASH/VS MODE"),
            MenuString(0x0FFE34,  4, "ON",          "Compartido: HOW TO PLAY/CONTINUE/CONT.SERVICE/BLOOD/FLASH/VS MODE"),
            MenuString(0x0FFE38,  4, "1",           "Compartido: DIFFICULTY 1 / BGM·SE VOLUME 1"),
            MenuString(0x0FFE3C,  4, "2",           "Compartido: DIFFICULTY 2 / BGM·SE VOLUME 2"),
            MenuString(0x0FFE40,  4, "3",           "Compartido: DIFFICULTY 3 / BGM·SE VOLUME 3"),
            MenuString(0x0FFE44,  4, "4",           "DIFFICULTY: 4"),
            MenuString(0x0FFE48,  4, "5",           "DIFFICULTY: 5"),
            MenuString(0x0FFE4C,  4, "6",           "DIFFICULTY: 6"),
            MenuString(0x0FFE50,  4, "7",           "DIFFICULTY: 7"),
            MenuString(0x0FFE54,  4, "8",           "DIFFICULTY: 8"),
            MenuString(0x0FFE58,  8, "WITHOUT",     "VERSUS LIMIT: Sin límite"),
            MenuString(0x0FFE60, 12, "BEAT BY 10",  "VERSUS LIMIT: Ganar por 10"),
            MenuString(0x0FFE6C, 12, "BEAT BY 20",  "VERSUS LIMIT: Ganar por 20"),
            MenuString(0x0FFE78, 12, "BEAT BY 30",  "VERSUS LIMIT: Ganar por 30"),
            MenuString(0x0FFEF0,  4, "0",           "BGM·SE VOLUME: nivel 0"),
        ],
    )

    # --- GAME SETTINGS Página 2 ---
    menus['game_settings_p2'] = MenuDef(
        name="GAME SETTINGS (Página 2)",
        description="Opciones de juego - segunda página (tras >NEXT PAGE)",
        strings=[
            MenuString(0x0FFD70, 16, ">NEXT PAGE    ",              "Ir a página 1 (compartido)"),
            MenuString(0x0FFE84, 16, "FLASH         ",              "Flash"),
            MenuString(0x0FFE94, 16, "VS MODE       ",              "Modo Versus"),
            MenuString(0x0FFEA4, 16, "BGM VOLUME    ",              "Volumen BGM"),
            MenuString(0x0FFEB4, 16, "SE VOLUME     ",              "Volumen SE"),
            MenuString(0x0FFEC4, 16, "BUTTON SETTINGS",             "Abre submenú botones"),
            MenuString(0x0FFED4, 28, "RETURN TO FACTORY SETTINGS",  "Restaurar fábrica"),
            MenuString(0x0FFDF0, 16, "SAVE&EXIT     ",              "Guardar y salir (compartido)"),
        ],
    )

    # --- BUTTON SETTINGS ---
    menus['button_settings'] = MenuDef(
        name="BUTTON SETTINGS",
        description="Submenú de configuración de botones (desde Página 2)",
        strings=[
            MenuString(0x0FFEC4, 16, "BUTTON SETTINGS",            "Título (compartido con P2)"),
            MenuString(0x0FFEF4, 24, "A/LIGHT PUNCH        :",    "Botón A"),
            MenuString(0x0FFF0C, 24, "B/LIGHT KICK         :",    "Botón B"),
            MenuString(0x0FFF24, 24, "C/STRONG PUNCH       :",    "Botón C"),
            MenuString(0x0FFF3C, 24, "D/STRONG KICK        :",    "Botón D"),
            MenuString(0x0FFF54, 24, "E/SPECIAL ATTACK     :",    "Botón E"),
            MenuString(0x0FFF6C,  8, "SAVE&EXIT",                 "Guardar y salir"),
            MenuString(0x0FFF78,  8, "SHOT 1",                    "Valor: Shot 1"),
            MenuString(0x0FFF80,  8, "SHOT 2",                    "Valor: Shot 2"),
            MenuString(0x0FFF88,  8, "SHOT 3",                    "Valor: Shot 3"),
            MenuString(0x0FFF90,  8, "SHOT 4",                    "Valor: Shot 4"),
            MenuString(0x0FFF98,  8, "SHOT 5",                    "Valor: Shot 5"),
        ],
    )

    # --- TIME RELEASE SETTINGS ---
    menus['time_release'] = MenuDef(
        name="TIME RELEASE SETTINGS",
        description="Menú oculto de desbloqueo temporal de personajes",
        strings=[
            MenuString(0x0FFFA0, 24, "TIME RELEASE SETTINGS", "Título"),
            MenuString(0x0FFFB8, 16, "RELEASE TYPE :",        "Tipo de desbloqueo"),
            MenuString(0x0FFFC8, 16, "NO SAVE&EXIT",          "Salir sin guardar"),
            MenuString(0x0FFFD8,  8, " TYPE 0",               "Tipo 0"),
            MenuString(0x0FFFE0,  8, " TYPE 1",               "Tipo 1"),
            MenuString(0x0FFFE8,  8, " TYPE 2",               "Tipo 2"),
            MenuString(0x0FFFF0,  8, " TYPE 3",               "Tipo 3"),
            MenuString(0x0FFFF8,  8, " TYPE 4",               "Tipo 4"),
            MenuString(0x100000,  8, " TYPE 5",               "Tipo 5"),
            MenuString(0x100008, 16, "RELEASE CHARA",         "Personaje a desbloquear"),
            MenuString(0x100018, 12, "NO CHARA",              "Sin personaje"),
            MenuString(0x100024, 12, "ADELHIDE",              "Adelheid Bernstein"),
            MenuString(0x100030,  4, "GAI",                   "Gai Tendo"),
            MenuString(0x100034,  8, "SILBER",                "Silber"),
            MenuString(0x10003C,  8, "JAZU",                  "Jazu"),
            MenuString(0x100044,  8, "HAYATE",                "Hayate"),
            MenuString(0x10004C,  4, "?",                     "Personaje desconocido"),
        ],
    )

    # --- DEBUG SETTINGS (opciones de depuración) ---
    menus['debug'] = MenuDef(
        name="DEBUG SETTINGS",
        description="Opciones de depuración del modo desarrollo",
        strings=[
            MenuString(0x100050, 16, "MUTEKI      :", "Invencibilidad"),
            MenuString(0x100060, 16, "No Life     :", "Sin vida"),
            MenuString(0x100070, 16, "Death       :", "Muerte instantánea"),
            MenuString(0x100080, 16, "Undead      :", "Inmortal"),
            MenuString(0x100090, 16, "Time Stop   :", "Parar temporizador"),
            MenuString(0x1000A0, 16, "Time Down   :", "Temporizador acelerado"),
            MenuString(0x1000B0, 16, "Time Over   :", "Tiempo agotado"),
            MenuString(0x1000C0, 16, "Wait        :", "Esperar"),
            MenuString(0x1000D0, 16, "Pause       :", "Pausa"),
            MenuString(0x1000E0, 16, "Still       :", "Congelar"),
            MenuString(0x1000F0, 16, "CP          :", "Control CPU"),
            MenuString(0x100100, 16, "Rect        :", "Hitboxes/colisión"),
            MenuString(0x100110, 16, "P Recovery  :", "Recuperación power"),
            MenuString(0x100120, 16, "P Max       :", "Power máximo"),
            MenuString(0x100130, 16, "S Max       :", "Super máximo"),
            MenuString(0x100140, 16, "Seq Stop    :", "Parar secuencias"),
            MenuString(0x100150, 16, "Watch       :", "Modo observador"),
            MenuString(0x100160, 16, "Soft Reset  :", "Reset por software"),
            MenuString(0x100170, 16, "Vs Reset    :", "Reset versus"),
            MenuString(0x100180, 16, "Cpu Select  :", "Selección CPU"),
            MenuString(0x100190, 16, "Stage Select:", "Selección escenario"),
            MenuString(0x1001A0, 16, "Sound Test  :", "Test de sonido"),
            MenuString(0x1001B0, 16, "Hori        :", "Horizontal"),
            MenuString(0x1001C0, 16, "Status      :", "Estado"),
            MenuString(0x1001D0, 16, "COMMAND BUFF:", "Buffer de comandos"),
            MenuString(0x1001E0, 16, "Debug Disp0 :", "Display debug 0"),
            MenuString(0x1001F0, 16, "F PARA Disp :", "Display parámetros"),
        ],
    )

    # --- DEBUG SETTINGS EXTENDIDO ---
    menus['debug_ext'] = MenuDef(
        name="DEBUG SETTINGS (Extendido)",
        description="Opciones avanzadas de desarrollo",
        strings=[
            MenuString(0x100200, 16, "ACTION TOOL :", "Herramienta de acciones"),
            MenuString(0x100210, 16, "CONVERSION  :", "Conversión"),
            MenuString(0x100220, 16, "COKPIT OFF  :", "Desactivar HUD"),
            MenuString(0x100230, 16, "DIST ON     :", "Distancia ON"),
            MenuString(0x100240, 16, "TASK ON     :", "Tareas ON"),
            MenuString(0x100250, 16, "SEQ DISP    :", "Display secuencias"),
            MenuString(0x100260, 16, "SEQ TOOL    :", "Herramienta secuencias"),
            MenuString(0x100270, 16, "PAL TOOL    :", "Herramienta paletas"),
            MenuString(0x100280, 16, "FRONT DISP  :", "Display frontal"),
            MenuString(0x100290, 16, "SHUTTER OFF :", "Shutter OFF"),
            MenuString(0x1002A0, 16, "SURVIVAL    :", "Supervivencia"),
            MenuString(0x1002B0, 16, "SHADOW      :", "Sombras"),
            MenuString(0x1002C0, 16, "MEM VIEW    :", "Visor de memoria"),
            MenuString(0x1002D0, 16, "QUICK FREE  :", "Free play rápido"),
            MenuString(0x1002E0, 16, "SAVING FREE :", "Guardado libre"),
            MenuString(0x1002F0, 16, "NET ST DISP :", "Display red"),
            MenuString(0x100300, 16, "L CMD FREE  :", "Comandos largos libres"),
            MenuString(0x100310, 16, "MODE TIMEOFF:", "Modo sin tiempo"),
            MenuString(0x100320, 16, "DIR SPRITE  :", "Sprites directos"),
            MenuString(0x100330, 16, "PS GAI      :", "Player Select: GAI"),
            MenuString(0x100340, 16, "PS HAYATE   :", "Player Select: HAYATE"),
            MenuString(0x100350, 16, "PS ADELHIDE :", "Player Select: ADELHIDE"),
            MenuString(0x100360, 16, "PS SILBER   :", "Player Select: SILBER"),
            MenuString(0x100370, 16, "PS JAZU     :", "Player Select: JAZU"),
            MenuString(0x100380, 16, "PS SHION    :", "Player Select: SHION"),
            MenuString(0x100390, 16, "PS MAGAKI   :", "Player Select: MAGAKI"),
            MenuString(0x1003A0, 16, "PS SAME     :", "Player Select: SAME"),
            MenuString(0x1003B0, 16, "DAMAGE      :", "Control de daño"),
            MenuString(0x1003C0, 16, "BILINAER 1P :", "Bilineal 1P"),
            MenuString(0x1003D0, 16, "BILINAER 2P :", "Bilineal 2P"),
            MenuString(0x1003E0, 16, "BEAR REVISE :", "Revisión bear"),
            MenuString(0x1003F0, 16, "PIYO MUTEKI :", "Invencible en dizzy"),
            MenuString(0x100400, 16, "GRAD MUTEKI :", "Invencible en grab"),
            MenuString(0x100410, 16, "FIX OFF     :", "Correcciones OFF"),
            MenuString(0x100420, 16, "COMMAND DISP:", "Display comandos"),
            MenuString(0x100430, 16, "COMMAND LIST:", "Lista comandos"),
        ],
    )

    # --- SYSTEM SETTINGS ---
    menus['system_settings'] = MenuDef(
        name="SYSTEM SETTINGS",
        description="Ajustes del sistema (región, idioma, audio)",
        strings=[
            MenuString(0x10416C, 16, "SYSTEM SETTINGS", "Título"),
            MenuString(0x10417C,  8, "AREA",            "Área/Región"),
            MenuString(0x104184, 12, "LANGUAGE",        "Idioma"),
            MenuString(0x104190, 16, "ADVERTISE SOUND", "Sonido demo"),
            MenuString(0x1041A0, 12, "AUDIO MODE",      "Modo de audio"),
            MenuString(0x1041AC, 16, "SOUND VOLUME",    "Volumen"),
            MenuString(0x1041BC, 12, "SAVE&EXIT",       "Guardar y salir"),
            MenuString(0x1041C8,  8, "JAPAN",           "Región: Japón"),
            MenuString(0x1041D0, 16, "NORTH AMERICA",   "Región: Norteamérica"),
            MenuString(0x1041E0,  8, "EUROPE",          "Región: Europa"),
            MenuString(0x1041E8,  8, "OTHER",           "Región: Otro"),
            MenuString(0x1041F0, 12, "JAPANESE",        "Idioma: Japonés"),
            MenuString(0x1041FC,  8, "ENGLISH",         "Idioma: Inglés"),
            MenuString(0x104204,  8, "SPANISH",         "Idioma: Español"),
            MenuString(0x10420C, 12, "PORTUGUESE",      "Idioma: Portugués"),
            MenuString(0x104218,  8, "ITALIAN",         "Idioma: Italiano"),
            MenuString(0x104220, 16, "CHINESE SIMPLE",  "Idioma: Chino simplificado"),
            MenuString(0x104230, 16, "CHINESE TRAD",    "Idioma: Chino tradicional"),
            MenuString(0x104240,  4, "ON",              "Activado"),
            MenuString(0x104244,  4, "OFF",             "Desactivado"),
            MenuString(0x104248,  8, "MONO",            "Audio: Mono"),
            MenuString(0x104250,  8, "STEREO",          "Audio: Estéreo"),
        ],
    )

    # --- SYSTEM MENU ---
    menus['system_menu'] = MenuDef(
        name="SYSTEM MENU",
        description="Menú principal del Test Mode",
        strings=[
            MenuString(0x104530, 12, "SYSTEM MENU",      "Título"),
            MenuString(0x10453C, 12, "TEST MODE",        "Modo test"),
            MenuString(0x104548, 16, "COIN SETTINGS",    "Config. monedas"),
            MenuString(0x104558, 16, "CONFIGURATION",    "Configuración"),
            MenuString(0x104568, 12, "BOOKKEEPING",      "Contabilidad"),
            MenuString(0x104574, 16, "BACKUP CLEAR",     "Borrar backup"),
            MenuString(0x104584, 20, "NETWORK SETTINGS", "Config. red"),
            MenuString(0x104598,  8, "EXIT",             "Salir"),
        ],
    )

    # --- TEST MODE ---
    menus['test_mode'] = MenuDef(
        name="TEST MODE",
        description="Menú de pruebas de diagnóstico",
        strings=[
            MenuString(0x10464C, 12, "TEST MODE",   "Título"),
            MenuString(0x104658, 12, "COLOR TEST",  "Test de color"),
            MenuString(0x104664, 12, "CROSS HATCH", "Cruz de calibración"),
            MenuString(0x104670, 12, "I/O TEST",    "Test de I/O"),
            MenuString(0x10467C, 12, "SOUND TEST",  "Test de sonido"),
            MenuString(0x104688, 12, "MEMORY TEST", "Test de memoria"),
            MenuString(0x104694,  8, "EXIT",        "Salir"),
        ],
    )

    # --- CONFIGURATION ---
    menus['configuration'] = MenuDef(
        name="CONFIGURATION",
        description="Menú de configuración del arcade",
        strings=[
            MenuString(0x104CB0, 16, "CONFIGURATION",          "Título"),
            MenuString(0x104CC0, 16, "SYSTEM SETTINGS",        "Ajustes sistema"),
            MenuString(0x104CD0, 16, "CLOCK SETTING",          "Ajuste de reloj"),
            MenuString(0x104CE0, 16, "GAME SETTINGS",          "Ajustes de juego"),
            MenuString(0x104CF0, 24, "COMMUNICATION SETTINGS", "Ajustes comunicación"),
            MenuString(0x104D08,  8, "EXIT",                   "Salir"),
        ],
    )

    # --- COIN SETTINGS ---
    menus['coin_settings'] = MenuDef(
        name="COIN SETTINGS",
        description="Configuración de créditos y monedas",
        strings=[
            MenuString(0x1049B4, 16, "COIN SETTINGS",               "Título"),
            MenuString(0x1049C4, 24, "GAME MODE       NORMAL",      "Modo de juego normal"),
            MenuString(0x1049DC, 24, "COIN CHUTE TYPE COMMON",      "Tipo monedero común"),
            MenuString(0x1049F4, 28, "COIN CHUTE #A   SETTING #",   "Monedero A setting"),
            MenuString(0x104A10, 28, "COIN CHUTE #B   SETTING #",   "Monedero B setting"),
            MenuString(0x104A40, 12, "SAVE&EXIT",                   "Guardar y salir"),
            MenuString(0x104A7C, 28, "COIN CHUTE TYPE INDIVIDUAL",  "Tipo monedero individual"),
            MenuString(0x104ACC, 28, "GAME MODE       FREE PLAY",   "Modo free play"),
        ],
    )

    return menus


MENU_DEFS = _build_menu_defs()


# ---------------------------------------------------------------------------
# Clase principal: ExecutableEditor
# ---------------------------------------------------------------------------

class ExecutableEditor:
    """Editor de ejecutable KOFXI Atomiswave."""

    def __init__(self, filepath: str):
        self.filepath = filepath
        self.data: Optional[bytearray] = None
        self.original_data: Optional[bytes] = None

    def load(self) -> bool:
        """Carga el archivo ejecutable en memoria."""
        if not os.path.isfile(self.filepath):
            print(f"Error: archivo no encontrado: {self.filepath}")
            return False
        with open(self.filepath, 'rb') as f:
            raw = f.read()
        self.original_data = raw
        self.data = bytearray(raw)
        return True

    def save(self, output_path: Optional[str] = None, backup: bool = True) -> bool:
        """Guarda el ejecutable modificado."""
        if self.data is None:
            print("Error: no hay datos cargados")
            return False

        target = output_path or self.filepath

        if backup and os.path.isfile(target) and target == self.filepath:
            bak = target + '.bak'
            if not os.path.isfile(bak):
                shutil.copy2(target, bak)
                print(f"  Backup creado: {bak}")

        with open(target, 'wb') as f:
            f.write(self.data)
        print(f"  Guardado: {target} ({len(self.data):,} bytes)")
        return True

    def has_changes(self) -> bool:
        """Verifica si hay cambios respecto al original."""
        return self.data != self.original_data

    # --- Lectura de strings ---

    def read_string(self, offset: int, max_len: int = 64) -> str:
        """Lee un string null-terminated desde el offset."""
        end = offset
        while end < len(self.data) and end < offset + max_len and self.data[end] != 0:
            end += 1
        return self.data[offset:end].decode('ascii', errors='replace')

    def write_string(self, offset: int, slot_size: int, new_text: str) -> bool:
        """Escribe un string en el slot, rellenando con 0x00."""
        encoded = new_text.encode('ascii', errors='replace')
        max_len = slot_size - 1  # dejar al menos 1 byte para null
        if len(encoded) > max_len:
            print(f"  Error: texto demasiado largo ({len(encoded)} > {max_len} chars)")
            print(f"         Slot en 0x{offset:06X} tiene {slot_size} bytes (máximo {max_len} caracteres)")
            return False
        # Escribir el string + relleno de ceros
        self.data[offset:offset + slot_size] = encoded.ljust(slot_size, b'\x00')
        return True

    # --- Lectura/escritura de valores ---

    def read_u32(self, offset: int) -> int:
        """Lee un u32 little-endian."""
        return struct.unpack_from('<I', self.data, offset)[0]

    def write_u32(self, offset: int, value: int):
        """Escribe un u32 little-endian."""
        struct.pack_into('<I', self.data, offset, value)

    def read_u16(self, offset: int) -> int:
        """Lee un u16 little-endian."""
        return struct.unpack_from('<H', self.data, offset)[0]

    def write_u16(self, offset: int, value: int):
        """Escribe un u16 little-endian."""
        struct.pack_into('<H', self.data, offset, value)

    # --- Header ---

    def get_header(self) -> dict:
        """Lee todos los campos del header."""
        return {
            'system_id':  self.read_string(HEADER_SYSTEM_ID[0],  HEADER_SYSTEM_ID[1]),
            'publisher':  self.read_string(HEADER_PUBLISHER[0],  HEADER_PUBLISHER[1]),
            'game_title': self.read_string(HEADER_GAME_TITLE[0], HEADER_GAME_TITLE[1]),
            'build_date': self.read_string(HEADER_BUILD_DATE[0], HEADER_BUILD_DATE[1]),
            'mpr_offset': self.read_u32(HEADER_MPR_OFFSET),
            'load_offset': self.read_u32(HEADER_LOAD_OFF),
            'game_pc':    self.read_u32(HEADER_GAME_PC),
            'prog_size':  self.read_u32(HEADER_PROG_SIZE),
            'test_pc':    self.read_u32(HEADER_TEST_PC),
        }

    def set_header_string(self, field_name: str, value: str) -> bool:
        """Modifica un campo string del header."""
        fields = {
            'system_id':  HEADER_SYSTEM_ID,
            'publisher':  HEADER_PUBLISHER,
            'game_title': HEADER_GAME_TITLE,
            'build_date': HEADER_BUILD_DATE,
        }
        if field_name not in fields:
            print(f"Error: campo desconocido '{field_name}'")
            print(f"  Campos válidos: {', '.join(fields.keys())}")
            return False
        offset, size = fields[field_name]
        return self.write_string(offset, size, value)

    def set_header_u32(self, field_name: str, value: int) -> bool:
        """Modifica un campo u32 del header."""
        fields = {
            'game_pc':    HEADER_GAME_PC,
            'test_pc':    HEADER_TEST_PC,
            'mpr_offset': HEADER_MPR_OFFSET,
            'load_offset': HEADER_LOAD_OFF,
            'prog_size':  HEADER_PROG_SIZE,
        }
        if field_name not in fields:
            print(f"Error: campo desconocido '{field_name}'")
            print(f"  Campos válidos: {', '.join(fields.keys())}")
            return False
        self.write_u32(fields[field_name], value)
        return True

    # --- Menu colors ---

    def scan_color_records(self, start: int = 0x0FF800, end: int = 0x0FFD60) -> List[ColorRecord]:
        """Escanea registros de color RGBA en el rango dado."""
        records = []
        off = start
        while off < end - 15:
            color = struct.unpack_from('<I', self.data, off)[0]
            alpha = (color >> 24) & 0xFF
            if alpha == 0xFF:
                r = (color >> 0) & 0xFF
                g = (color >> 8) & 0xFF
                b = (color >> 16) & 0xFF
                row = self.read_u16(off + 4)
                col = self.read_u16(off + 6)
                ptr = self.read_u32(off + 8)
                if (ptr >> 24) == 0x8C and row < 64 and col < 64:
                    records.append(ColorRecord(
                        offset=off, r=r, g=g, b=b, a=alpha,
                        row=row, col=col,
                        context=f"ptr=0x{ptr:08X}",
                    ))
            off += 4
        return records

    def scan_config_colors(self) -> List[ColorRecord]:
        """Escanea registros de color en el área de CONFIG MENU."""
        return self.scan_color_records(0x104C60, 0x104CB0)

    # --- Hex dump ---

    def dump_hex(self, offset: int, length: int = 256) -> str:
        """Genera un hex dump formateado."""
        lines = []
        end = min(offset + length, len(self.data))
        for i in range(offset, end, 16):
            row_data = self.data[i:min(i + 16, end)]
            hex_part = ' '.join(f'{b:02X}' for b in row_data)
            ascii_part = ''.join(chr(b) if 32 <= b < 127 else '.' for b in row_data)
            lines.append(f"  0x{i:06X}:  {hex_part:<48s}  {ascii_part}")
        return '\n'.join(lines)

    # --- Patch (escritura directa de bytes) ---

    def patch_bytes(self, offset: int, hex_str: str) -> bool:
        """Escribe bytes directos en el offset."""
        try:
            raw = bytes.fromhex(hex_str.replace(' ', '').replace('0x', ''))
        except ValueError as e:
            print(f"Error: bytes hex inválidos: {e}")
            return False
        if offset + len(raw) > len(self.data):
            print(f"Error: escritura fuera de rango (0x{offset:X} + {len(raw)} > 0x{len(self.data):X})")
            return False
        self.data[offset:offset + len(raw)] = raw
        print(f"  Patcheado {len(raw)} bytes en 0x{offset:06X}")
        return True


# ---------------------------------------------------------------------------
# Comandos CLI
# ---------------------------------------------------------------------------

def cmd_info(editor: ExecutableEditor, args):
    """Muestra información general del ejecutable."""
    header = editor.get_header()
    print("\n=== Ejecutable KOFXI Atomiswave ===")
    print(f"  Archivo:     {editor.filepath}")
    print(f"  Tamaño:      {len(editor.data):,} bytes ({len(editor.data) / (1024*1024):.1f} MB)")
    print()
    print("=== Cabecera Boot ===")
    print(f"  System ID:   {header['system_id']!r}")
    print(f"  Publisher:   {header['publisher']!r}")
    print(f"  Título:      {header['game_title']!r}")
    print(f"  Fecha build: {header['build_date']}")
    print(f"  MPR offset:  0x{header['mpr_offset']:08X}")
    print(f"  Load offset: 0x{header['load_offset']:08X}")
    print(f"  Game PC:     0x{header['game_pc']:08X}")
    print(f"  Test PC:     0x{header['test_pc']:08X}")
    print(f"  Prog size:   0x{header['prog_size']:08X} ({header['prog_size']:,} bytes)")

    print("\n=== Menús disponibles ===")
    for key, menu in MENU_DEFS.items():
        print(f"  {key:25s}  {menu.name} ({len(menu.strings)} strings)")

    print("\n=== Personajes ocultos (code patches) ===")
    for offset, n_words, orig_words, patch_words, name in _UNLOCK_PATCHES:
        current_words = tuple(editor.read_u16(offset + i * 2) for i in range(n_words))
        if current_words == patch_words:
            status = "DESBLOQUEADO"
        elif current_words == orig_words:
            status = "bloqueado (original)"
        else:
            status = f"DESCONOCIDO ({' '.join(f'0x{w:04X}' for w in current_words)})"
        print(f"  {name:40s}  0x{offset:06X}  {status}")

    # Check for old broken patches (input processing bt→nop)
    old_nops = sum(1 for off, _ in _OLD_BROKEN_PATCHES
                   if editor.read_u16(off) == SH4_NOP)
    if old_nops > 0:
        print(f"\n  ⚠ ADVERTENCIA: {old_nops} parches antiguos (bt→nop en input) detectados.")
        print(f"    Estos parches rompen el joystick. Ejecutar unlock-chars para corregir.")

    return 0


def cmd_header(editor: ExecutableEditor, args):
    """Muestra el header detallado."""
    header = editor.get_header()
    print("\n=== Cabecera Atomiswave Boot ===")
    print(f"  system_id  = {header['system_id']!r}")
    print(f"  publisher  = {header['publisher']!r}")
    print(f"  game_title = {header['game_title']!r}")
    print(f"  build_date = {header['build_date']!r}")
    print(f"  mpr_offset = 0x{header['mpr_offset']:08X}")
    print(f"  load_offset= 0x{header['load_offset']:08X}")
    print(f"  game_pc    = 0x{header['game_pc']:08X}  (SH-4 → phys 0x{header['game_pc'] & 0x1FFFFFFF:08X})")
    print(f"  test_pc    = 0x{header['test_pc']:08X}  (SH-4 → phys 0x{header['test_pc'] & 0x1FFFFFFF:08X})")
    print(f"  prog_size  = 0x{header['prog_size']:08X}  ({header['prog_size']:,} bytes)")
    print()
    print("  Para modificar: src/exe_editor.py <archivo> set-header <campo> <valor>")
    print("    Campos string: system_id, publisher, game_title, build_date")
    print("    Campos u32:    game_pc, test_pc, mpr_offset, load_offset, prog_size")
    return 0


def cmd_set_header(editor: ExecutableEditor, args):
    """Modifica un campo del header."""
    field_name = args.field
    value = args.value

    # Determinar si es string o u32
    u32_fields = {'game_pc', 'test_pc', 'mpr_offset', 'load_offset', 'prog_size'}
    if field_name in u32_fields:
        try:
            int_val = int(value, 0)
        except ValueError:
            print(f"Error: valor inválido para {field_name}: {value}")
            return 1
        print(f"  Modificando header.{field_name} = 0x{int_val:08X}")
        if not editor.set_header_u32(field_name, int_val):
            return 1
    else:
        print(f"  Modificando header.{field_name} = {value!r}")
        if not editor.set_header_string(field_name, value):
            return 1

    editor.save(args.output)
    return 0


def cmd_strings(editor: ExecutableEditor, args):
    """Lista los strings de un menú o de todos los menús."""
    menu_filter = args.menu

    if menu_filter and menu_filter not in MENU_DEFS:
        print(f"Error: menú desconocido '{menu_filter}'")
        print(f"  Menús disponibles: {', '.join(MENU_DEFS.keys())}")
        return 1

    menus_to_show = {menu_filter: MENU_DEFS[menu_filter]} if menu_filter else MENU_DEFS

    for key, menu in menus_to_show.items():
        print(f"\n=== {menu.name} === [{key}]")
        print(f"  {menu.description}")
        print()
        for i, ms in enumerate(menu.strings):
            current = editor.read_string(ms.offset, ms.slot_size)
            modified = " *" if current != ms.original else ""
            print(f"  [{i:2d}] 0x{ms.offset:06X}  slot={ms.slot_size:2d}B"
                  f"  {current!r:30s}  {ms.label}{modified}")

    print(f"\n  Para modificar: src/exe_editor.py <archivo> set-string <offset_hex> \"NUEVO TEXTO\"")
    return 0


def cmd_set_string(editor: ExecutableEditor, args):
    """Modifica un string en el ejecutable."""
    try:
        offset = int(args.offset, 0)
    except ValueError:
        print(f"Error: offset inválido: {args.offset}")
        return 1

    new_text = args.text

    # Buscar el string en las definiciones de menú para obtener el slot_size
    slot_size = None
    for menu in MENU_DEFS.values():
        for ms in menu.strings:
            if ms.offset == offset:
                slot_size = ms.slot_size
                break
        if slot_size is not None:
            break

    if slot_size is None:
        # Offset no está en las definiciones — intentar detectar el slot
        print(f"  Advertencia: offset 0x{offset:06X} no está en las definiciones de menú")
        # Escanear hasta el siguiente string o hasta 64 bytes
        end = offset
        while end < len(editor.data) and end < offset + 64 and editor.data[end] != 0:
            end += 1
        # Incluir los nulls de padding
        pad_end = end
        while pad_end < len(editor.data) and pad_end < offset + 64 and editor.data[pad_end] == 0:
            pad_end += 1
        slot_size = pad_end - offset
        print(f"  Slot detectado automáticamente: {slot_size} bytes")

    old_text = editor.read_string(offset, slot_size)
    print(f"  Offset:   0x{offset:06X}")
    print(f"  Slot:     {slot_size} bytes (máximo {slot_size - 1} caracteres)")
    print(f"  Antes:    {old_text!r}")
    print(f"  Después:  {new_text!r}")

    if not editor.write_string(offset, slot_size, new_text):
        return 1

    editor.save(args.output)
    return 0


def cmd_colors(editor: ExecutableEditor, args):
    """Lista los registros de color RGBA en la configuración de menú."""
    print("\n=== Registros de Color RGBA (Game Settings) ===")
    records = editor.scan_color_records()
    for rec in records:
        print(f"  0x{rec.offset:06X}:  R={rec.r:3d} G={rec.g:3d} B={rec.b:3d} A={rec.a:3d}"
              f"  row={rec.row:2d} col={rec.col:2d}  {rec.context}")

    print(f"\n  Total: {len(records)} registros de color")

    print("\n=== Registros de Color RGBA (Config Menu) ===")
    config_records = editor.scan_config_colors()
    for rec in config_records:
        print(f"  0x{rec.offset:06X}:  R={rec.r:3d} G={rec.g:3d} B={rec.b:3d} A={rec.a:3d}"
              f"  row={rec.row:2d} col={rec.col:2d}  {rec.context}")

    print(f"\n  Total: {len(config_records)} registros de color")
    print(f"\n  Para modificar: src/exe_editor.py <archivo> set-color <offset_hex> <RRGGBB>")
    return 0


def cmd_set_color(editor: ExecutableEditor, args):
    """Modifica un registro de color RGBA."""
    try:
        offset = int(args.offset, 0)
    except ValueError:
        print(f"Error: offset inválido: {args.offset}")
        return 1

    hex_color = args.color.lstrip('#').upper()
    if len(hex_color) == 6:
        hex_color += 'FF'  # agregar alpha=255
    if len(hex_color) != 8:
        print(f"Error: formato de color inválido: {args.color}")
        print(f"  Use RRGGBB o RRGGBBAA (hex)")
        return 1

    r = int(hex_color[0:2], 16)
    g = int(hex_color[2:4], 16)
    b = int(hex_color[4:6], 16)
    a = int(hex_color[6:8], 16)

    old_val = editor.read_u32(offset)
    new_val = r | (g << 8) | (b << 16) | (a << 24)

    print(f"  Offset: 0x{offset:06X}")
    print(f"  Antes:  0x{old_val:08X} (R={old_val & 0xFF} G={(old_val >> 8) & 0xFF}"
          f" B={(old_val >> 16) & 0xFF} A={(old_val >> 24) & 0xFF})")
    print(f"  Después: 0x{new_val:08X} (R={r} G={g} B={b} A={a})")

    editor.write_u32(offset, new_val)
    editor.save(args.output)
    return 0


def cmd_time_release(editor: ExecutableEditor, args):
    """Muestra el estado del menú Time Release."""
    menu = MENU_DEFS['time_release']
    print(f"\n=== {menu.name} ===")
    print(f"  {menu.description}")
    print(f"  (Este menú está OCULTO en el juego original)")
    print()

    for i, ms in enumerate(menu.strings):
        current = editor.read_string(ms.offset, ms.slot_size)
        print(f"  [{i:2d}] 0x{ms.offset:06X}  {current!r:25s}  {ms.label}")

    # Mostrar las opciones de modificación
    print()
    print("  Comandos de modificación:")
    print("    src/exe_editor.py <archivo> set-string 0x100024 \"BERNSTEIN\"    # Renombrar personaje")
    print("    src/exe_editor.py <archivo> set-string 0x0FFFA0 \"UNLOCK MENU\"  # Renombrar título")
    return 0


def cmd_debug(editor: ExecutableEditor, args):
    """Muestra las opciones de debug."""
    for key in ('debug', 'debug_ext'):
        menu = MENU_DEFS[key]
        print(f"\n=== {menu.name} ===")
        print(f"  {menu.description}")
        print()
        for i, ms in enumerate(menu.strings):
            current = editor.read_string(ms.offset, ms.slot_size)
            print(f"  [{i:2d}] 0x{ms.offset:06X}  {current!r:20s}  {ms.label}")
    return 0


def cmd_unlock_chars(editor: ExecutableEditor, args):
    """Desbloquea (o bloquea) personajes ocultos parcheando el código SH-4."""
    lock = args.lock
    action = "Bloqueando" if lock else "Desbloqueando"

    print(f"\n=== {action} personajes ocultos (code patch) ===\n")

    changed = 0
    errors = 0

    # Paso 1: Revertir parches antiguos (bt→nop en input processing) si existen
    old_reverted = 0
    for bt_off, orig_bt in _OLD_BROKEN_PATCHES:
        current = editor.read_u16(bt_off)
        if current == SH4_NOP:
            editor.write_u16(bt_off, orig_bt)
            old_reverted += 1
    if old_reverted > 0:
        print(f"  Revertidos {old_reverted} parches antiguos (bt→nop en input processing)")
        print(f"  (Estos parches eran incorrectos y rompían el joystick)\n")
        changed += old_reverted

    # Paso 2: Aplicar o revertir los parches correctos
    for offset, n_words, orig_words, patch_words, name in _UNLOCK_PATCHES:
        current_words = tuple(editor.read_u16(offset + i * 2) for i in range(n_words))

        if lock:
            # Restaurar bytes originales
            if current_words == orig_words:
                print(f"  {name:40s}  ya bloqueado")
            elif current_words == patch_words:
                for i, w in enumerate(orig_words):
                    editor.write_u16(offset + i * 2, w)
                changed += 1
                print(f"  {name:40s}  0x{offset:06X}  restaurado")
            else:
                print(f"  {name:40s}  ERROR: bytes inesperados")
                errors += 1
        else:
            # Aplicar parche
            if current_words == patch_words:
                print(f"  {name:40s}  ya desbloqueado")
            elif current_words == orig_words:
                for i, w in enumerate(patch_words):
                    editor.write_u16(offset + i * 2, w)
                changed += 1
                print(f"  {name:40s}  0x{offset:06X}  parcheado")
            else:
                print(f"  {name:40s}  ERROR: bytes inesperados")
                errors += 1

    print()

    if errors:
        print(f"  ¡{errors} error(es)! Verificar integridad del ejecutable.")
        return 1

    if changed == 0:
        state = "desbloqueados" if not lock else "bloqueados"
        print(f"  Sin cambios — personajes ya estaban {state}.")
    else:
        print(f"  {changed} cambio(s) aplicado(s).")
        editor.save(args.output)

    return 0


def cmd_dump(editor: ExecutableEditor, args):
    """Hex dump de una región."""
    try:
        offset = int(args.offset, 0)
    except ValueError:
        print(f"Error: offset inválido: {args.offset}")
        return 1
    length = int(args.length, 0) if args.length else 256
    print(f"\n=== Hex Dump: 0x{offset:06X} ({length} bytes) ===\n")
    print(editor.dump_hex(offset, length))
    return 0


def cmd_patch(editor: ExecutableEditor, args):
    """Escribe bytes directos en un offset."""
    try:
        offset = int(args.offset, 0)
    except ValueError:
        print(f"Error: offset inválido: {args.offset}")
        return 1

    print(f"\n  Antes:")
    print(editor.dump_hex(offset, 32))

    if not editor.patch_bytes(offset, args.hex_bytes):
        return 1

    print(f"\n  Después:")
    print(editor.dump_hex(offset, 32))

    editor.save(args.output)
    return 0


def cmd_diff(editor: ExecutableEditor, args):
    """Muestra las diferencias entre el archivo original y el actual."""
    if editor.original_data is None:
        print("Error: no hay datos originales para comparar")
        return 1

    if not editor.has_changes():
        print("  No hay cambios respecto al original.")
        return 0

    print("\n=== Diferencias ===")
    diff_count = 0
    i = 0
    while i < len(editor.data):
        if editor.data[i] != editor.original_data[i]:
            # Encontrar el rango del cambio
            start = i
            while i < len(editor.data) and editor.data[i] != editor.original_data[i]:
                i += 1
            length = i - start
            diff_count += 1

            # Mostrar el bloque de start alineado a 16
            aligned_start = start & ~0xF
            aligned_end = min(((i + 15) & ~0xF), len(editor.data))

            print(f"\n  Cambio #{diff_count} en 0x{start:06X}-0x{start + length - 1:06X} ({length} bytes)")
            print(f"  Original:")
            for j in range(aligned_start, aligned_end, 16):
                row = editor.original_data[j:min(j + 16, aligned_end)]
                hex_part = ' '.join(f'{b:02X}' for b in row)
                ascii_part = ''.join(chr(b) if 32 <= b < 127 else '.' for b in row)
                print(f"    0x{j:06X}:  {hex_part:<48s}  {ascii_part}")
            print(f"  Modificado:")
            for j in range(aligned_start, aligned_end, 16):
                row = editor.data[j:min(j + 16, aligned_end)]
                hex_part = ' '.join(f'{b:02X}' for b in row)
                ascii_part = ''.join(chr(b) if 32 <= b < 127 else '.' for b in row)
                print(f"    0x{j:06X}:  {hex_part:<48s}  {ascii_part}")
        else:
            i += 1

    if diff_count == 0:
        print("  No hay cambios.")
    else:
        print(f"\n  Total: {diff_count} regiones modificadas")
    return 0


# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------

def main():
    parser = argparse.ArgumentParser(
        description="KOFXI Executable Editor — Modificar el ejecutable desencriptado de KOF XI (Atomiswave)",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Ejemplos:
  %(prog)s rom.dec info                              Información general
  %(prog)s rom.dec header                            Mostrar cabecera boot
  %(prog)s rom.dec set-header game_title "MI MOD"    Cambiar título
  %(prog)s rom.dec set-header build_date "20260101"  Cambiar fecha

  %(prog)s rom.dec strings                           Todos los strings
  %(prog)s rom.dec strings --menu time_release       Strings de Time Release
  %(prog)s rom.dec strings --menu system_menu        Strings del System Menu
  %(prog)s rom.dec set-string 0x104530 "MOD MENU"    Cambiar un string

  %(prog)s rom.dec colors                            Registros de color
  %(prog)s rom.dec set-color 0x0FFD50 FF0000         Color rojo

  %(prog)s rom.dec time-release                      Estado Time Release
  %(prog)s rom.dec debug                             Opciones de debug
  %(prog)s rom.dec unlock-chars                      Desbloquear personajes ocultos (code patch)
  %(prog)s rom.dec unlock-chars --lock               Re-bloquear personajes (restaurar bt)

  %(prog)s rom.dec dump 0x0FFFA0 128                 Hex dump
  %(prog)s rom.dec patch 0x104CA8 07000000           Patchear bytes (ej: count=7)
  %(prog)s rom.dec diff                              Mostrar cambios

Menús disponibles:
  game_settings_p1, game_settings_values, game_settings_p2,
  button_settings, time_release, debug, debug_ext,
  system_settings, system_menu, test_mode, configuration,
  coin_settings
        """,
    )
    parser.add_argument('file', help='Archivo ejecutable desencriptado (.dec / .dec_original)')
    parser.add_argument('-o', '--output', help='Archivo de salida (default: sobrescribir original)')

    subparsers = parser.add_subparsers(dest='command', help='Comando a ejecutar')

    # info
    subparsers.add_parser('info', help='Información general del ejecutable')

    # header
    subparsers.add_parser('header', help='Mostrar cabecera boot detallada')

    # set-header
    p_sh = subparsers.add_parser('set-header', help='Modificar campo del header')
    p_sh.add_argument('field', help='Campo a modificar (system_id, publisher, game_title, build_date, game_pc, test_pc, ...)')
    p_sh.add_argument('value', help='Nuevo valor (string o hex para u32)')

    # strings
    p_str = subparsers.add_parser('strings', help='Listar strings de menú')
    p_str.add_argument('--menu', help='Filtrar por menú (ej: time_release, system_menu, ...)')

    # set-string
    p_ss = subparsers.add_parser('set-string', help='Modificar un string')
    p_ss.add_argument('offset', help='Offset hex del string (ej: 0x104530)')
    p_ss.add_argument('text', help='Nuevo texto')

    # colors
    subparsers.add_parser('colors', help='Listar registros de color RGBA')

    # set-color
    p_sc = subparsers.add_parser('set-color', help='Modificar un color RGBA')
    p_sc.add_argument('offset', help='Offset hex del registro de color')
    p_sc.add_argument('color', help='Color en formato RRGGBB o RRGGBBAA (hex)')

    # time-release
    subparsers.add_parser('time-release', help='Estado del menú Time Release')

    # debug
    subparsers.add_parser('debug', help='Opciones de debug')

    # unlock-chars
    p_uc = subparsers.add_parser('unlock-chars', help='Desbloquear personajes ocultos (code patch SH-4)')
    p_uc.add_argument('--lock', action='store_true', help='Restaurar bloqueo original')

    # dump
    p_dump = subparsers.add_parser('dump', help='Hex dump de una región')
    p_dump.add_argument('offset', help='Offset hex')
    p_dump.add_argument('length', nargs='?', default='256', help='Longitud en bytes (default: 256)')

    # patch
    p_patch = subparsers.add_parser('patch', help='Escribir bytes directos en un offset')
    p_patch.add_argument('offset', help='Offset hex')
    p_patch.add_argument('hex_bytes', help='Bytes en hex (ej: FF00AA o "FF 00 AA")')

    # diff
    subparsers.add_parser('diff', help='Mostrar cambios vs original')

    args = parser.parse_args()

    if not args.command:
        parser.print_help()
        return 0

    editor = ExecutableEditor(args.file)
    if not editor.load():
        return 1

    commands = {
        'info':         cmd_info,
        'header':       cmd_header,
        'set-header':   cmd_set_header,
        'strings':      cmd_strings,
        'set-string':   cmd_set_string,
        'colors':       cmd_colors,
        'set-color':    cmd_set_color,
        'time-release': cmd_time_release,
        'debug':        cmd_debug,
        'unlock-chars': cmd_unlock_chars,
        'dump':         cmd_dump,
        'patch':        cmd_patch,
        'diff':         cmd_diff,
    }

    return commands[args.command](editor, args)


if __name__ == '__main__':
    sys.exit(main() or 0)
