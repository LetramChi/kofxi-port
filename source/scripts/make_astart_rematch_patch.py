#!/usr/bin/env python3
"""Baut den "A+Start / B+Start" Rematch-Patch fuer KOF XI Atomiswave (v10-Design).

Am Sieg-Screen (Szene 0x0308) entscheidet die Taste, die beim Start-Druck des
einsteigenden Verlierers gehalten wird (auf einer der beiden Seiten):
  - nur Start     -> unveraendert: "new challenger", kompletter Charakter-Select.
  - A + Start     -> direkt ins Match (Szene 0x0303): gleiche 6 Charaktere, gleiche
                     Reihenfolge, gleicher Leader, kein Select. Dazu wird die beim letzten
                     Order-Select bestaetigte Reihenfolge samt Leader-Flag wiederhergestellt
                     (siehe "Order-Backup" unten) und dann fn_8c0ca038 angesprungen.
  - B + Start     -> Leader-Select und Order-Select (fn_8c0699bc, Szene 0x0302) mit
                     denselben Charakteren, danach Match. Dazu wird vorher fuer beide
                     Seiten das Flag "Leader bereits gewaehlt" geloescht (Bit 1 in
                     team+0xA0; die Leader-Eingabe-Task fn_8c06b1e0 ueberspringt sich
                     sonst selbst und behaelt den alten Leader - normalerweise loescht der
                     Team-Wipe dieses Flag, den wir hier ja gerade vermeiden).
Jeder Einstieg kostet wie im Original einen Credit (ausser Free Play).

Mechanik: wenn eine Seite am Sieg-Screen per Start einsteigt, traegt der Szenen-Handler
`fn_8c06625c` als naechsten Callback der Haupt-Task ein (main.next, 0x8C213C60, via
fn_8c07a118). `fn_8c06625c` fordert Szene 0x030A an, wischt das Team der Seite
(fn_8c095854 -> fn_8c094bca) und startet den "new challenger"-Screen. Der Patch biegt alle
7 Literale, die die Adresse von `fn_8c06625c` als Callback laden, auf einen Wrapper um:
  0. Wipe-Pending-Maske 0x8C27CB5C == 0 -> normal weiter. (Nur fn_8c0dabc8/0x8c0dad16
     setzen sie, d.h. != 0 heisst: es ist wirklich gerade jemand eingestiegen. Noetig,
     weil der Arcade-Outcome-Dispatcher 0x8c0ce0c2 `fn_8c06625c` auch fuer Rang-Screens
     nutzt.)
  1. Szene != 0x0308 (Low-Byte des Szenen-Worts 0x8C27CB64 != 8) -> normal weiter.
  2. Rohe, aktiv-niedrige Eingabe-Worte beider Seiten (0x8C374208 1P / 0x8C375A08 2P)
     UND-verknuepfen: Bit 2 = A, Bit 10 = B. A -> RESTORE (-> fn_8c0ca038), sonst
     B -> BSEL (Leader-Flags loeschen -> fn_8c0699bc), sonst normal weiter.
  3. Rematch: Wipe-Pending-Maske loeschen (Team bleibt erhalten) und per Tail-Jump ins
     Ziel springen. Beide Ziele sind normale Haupt-Task-Callbacks (r4 = Task); die
     komplette Match-Initialisierung (Health/Stun/Guard 112, Meter, Point, Timer 99)
     macht das Spiel selbst (fn_8c0ca0c8 -> fn_8c0ca158).
"Normal weiter" ist ein Tail-Jump nach `fn_8c06625c` - plain Start bleibt unveraendert.

Es wird KEINE Instruktion in lebendem Code ueberschrieben: nur 7 Literal-Pool-Eintraege
(alle ausschliesslich von `mov.l ...,r4`-Callback-Ladern gelesen, per Scan verifiziert)
und zwei beweisbar tote Bloecke in `fn_8c0f8774`. Beide haengen am Byte 0x8C38C5BF, das
nirgends im Binary geschrieben wird (BSS, immer 0):
  - F3, 0x8c0f8790..0x8c0f87d8 (cmp/eq #2, bf 0x8c0f87d8): Wrapper-Code. ACHTUNG (in v6
    uebersehen): in diesem Block liegen zwei LEBENDE Literale (0x8c0f87c8 = 0x8c38c53e,
    0x8c0f87cc = 0x8c38c5bf); Code darf nur 0x8c0f8790..0x8c0f87c8 belegen.
  - F4, 0x8c0f87e2..0x8c0f8822 (cmp/eq #1, bf 0x8c0f8822): BSEL direkt am Blockanfang
    (so bleibt er fuer den Recomp-Translator ein statisch erreichbarer Block von
    fn_8c0f8774) und dahinter der gemeinsame Literal-Pool. Per Scan verifiziert: kein
    Sprung, kein PC-relativer Leser und kein roher Zeiger von aussen zielt in F3 oder F4.

Order-Backup: das Spiel dreht die Reihenfolge (team+0x78..0x7A) bei jedem KO zyklisch
weiter und loescht beim Verlierer das Leader-Flag (Bit 7 im Positions-Byte block+0x10 jedes
Mitglieds); die Match-Initialisierung nimmt einfach order[0] als Startkaempfer und nirgends
im RAM bleibt die urspruengliche Wahl erhalten. Deshalb:
  - SAVE: das Literal 0x8c069a74 (fn_8c0699bc traegt dort nach dem Order-Select
    fn_8c0ca038 als naechsten Callback ein; einziger Leser 0x8c069a1e) zeigt auf SAVE.
    SAVE kopiert fuer beide Seiten das Order-Wort und die drei Positions-Bytes in einen
    16-Byte-Puffer und springt nach fn_8c0ca038. Zu diesem Zeitpunkt sind Order und
    Leader-Flag final (per RAM-Watch gemessen: Schreiber 0x8C06DBxx waehrend 0x0302).
  - RESTORE (A+Start): kopiert den Puffer zurueck, dann fn_8c0ca038.
Beide Routinen samt Puffer liegen in `fn_8c0661bc` (0x8c0661bc..0x8c06625c): ein
unreferenzierter Zwilling von fn_8c06625c - kein roher Zeiger im ganzen ROM, kein bsr,
kein PC-relativer Leser von aussen; der Recomp-Translator fand ihn nur per Sweep. Der Puffer
ist mit der Standard-Reihenfolge vorbelegt, falls nie ein SAVE lief.

Geht von der UNVERAENDERTEN decrypted/ax3201p01.fmem1.dec aus, prueft alle erwarteten
Original-Bytes, verschluesselt mit src/aw_crypto.py (AWCrypto(0xD3)) und verifiziert den
Rundlauf. Schreibt <out>/dec/ax3201p01.fmem1.dec, <out>/rom/ax3201p01.fmem1 und
<out>/kofxi_payload.bin (Recomp-Payload, direkt nach
recomp/games/kofxi/extracted/kofxi_payload.bin kopierbar).

  py -3 scripts/make_astart_rematch_patch.py --out DIR [--no-scene-check]
"""
import argparse
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'src'))

KEY = 0xD3
BASE = 0x8C00FF00
PAYLOAD_OFF, PAYLOAD_LEN = 0x100, 0x122820

FN_RESULT_TASK = 0x8C06625C   # fn_8c06625c: "new challenger"-Flow (Szene 0x030A, Team-Wipe)
FN_VS_SCREEN = 0x8C0699BC     # fn_8c0699bc: VS-Screen (Szene 0x0302), danach fn_8c0ca038
FN_COMBAT = 0x8C0CA038        # fn_8c0ca038: Szene 0x0303, Match-Init via fn_8c0ca0c8/fn_8c0ca158
# Alle Literal-Pool-Eintraege mit dem Wert FN_RESULT_TASK (Ganz-ROM-Scan: genau diese 7;
# keine bsr-Aufrufer). Leser: 5 Szenen-Handler in fn_8c0da0dc (-> fn_8c07a118) und zwei
# Stellen im Outcome-Dispatcher (-> fn_8c079b32).
CALLBACK_LITERALS = [0x8C0CE0E0, 0x8C0CE3E4, 0x8C0DA73C, 0x8C0DA7E4, 0x8C0DA924, 0x8C0DA9C0,
                     0x8C0DAA94]

WIPE_PENDING = 0x8C27CB5C     # Bitmaske "Team dieser Seite beim naechsten fn_8c095854 wischen"
SCENE_LOW_OFF = 8             # 0x8C27CB64 (Szenen-Wort, Low-Byte) - WIPE_PENDING
SCENE_LOW_EXPECTED = 8        # Szene 0x0308
RAW_INPUT_2P = 0x8C375A08     # 16 Bit, aktiv-niedrig: Bit 2 = A, Bit 3 = Start, Bit 10 = B
RAW_INPUT_1P = 0x8C374208
BUTTON_BIT = 0x04             # A im Low-Byte, B im High-Byte (nach swap.b)

CAVE = 0x8C0F8790
CAVE_CODE_END = 0x8C0F87C8    # ab hier zwei lebende Literale (8 Byte)
ANCHOR_BF_ADDR, ANCHOR_BF_CODE = 0x8C0F878E, 0x8B23       # bf 0x8c0f87d8
LIVE_LITERALS = [(0x8C0F87C8, 0x8C38C53E), (0x8C0F87CC, 0x8C38C5BF)]

POOL_BLOCK = 0x8C0F87E2       # F4: BSEL-Code, dann Literale
POOL_END = 0x8C0F8822
TEAM0_FLAGS = 0x8C27CBF4      # team0+0xA0; Bit 1 = "Leader bereits gewaehlt"
LEADER_CHOSEN_MASK = 0xFD     # and-Maske, loescht Bit 1
POOL_ANCHOR_BF_ADDR, POOL_ANCHOR_BF_CODE = 0x8C0F87E0, 0x8B1F   # bf 0x8c0f8822
FN_EXIT = 0x8C0F8864          # gemeinsamer Ausgang von fn_8c0f8774

# Order-Backup (SAVE/RESTORE + Puffer) im unreferenzierten Zwilling fn_8c0661bc.
TWIN, TWIN_END = 0x8C0661BC, 0x8C06625C
TWIN_FIRST_WORD = 0x4F22          # sts.l pr,@-r15 (Original-Funktionskopf)
MATCH_START_LITERAL = 0x8C069A74  # in fn_8c0699bc: main.next = fn_8c0ca038 nach Order-Select
TEAM0_ORDER = 0x8C27CBCC          # team0+0x78 (Order-Wort); +0xE4 = Positions-Byte von Block 0
TEAM_STRIDE = 0x1F8
POS_FROM_ORDER = 0xE4             # (team+0x14C+0x10) - (team+0x78)
BLOCK_STRIDE = 0x20
BACKUP_DEFAULT = bytes([0, 1, 2, 0, 0x80, 1, 2, 0]) * 2


def off(addr):
    return addr - BASE


def enc_movl_pc(rn, instr_addr, target_addr):
    base_addr = (instr_addr & ~3) + 4
    delta = target_addr - base_addr
    assert target_addr % 4 == 0 and delta % 4 == 0 and 0 <= delta <= 1020, \
        (hex(instr_addr), hex(target_addr), delta)
    return 0xD000 | (rn << 8) | (delta // 4)


def enc_bf(addr, target):
    d = (target - (addr + 4)) // 2
    assert -128 <= d <= 127, d
    return 0x8B00 | (d & 0xFF)


def enc_bra(addr, target):
    d = (target - (addr + 4)) // 2
    assert -2048 <= d <= 2047, d
    return 0xA000 | (d & 0xFFF)


def build_wrapper(scene_check, restore_addr):
    """Liefert [(adresse, bytes)] fuer Wrapper-Code (F3), BSEL und Literal-Pool (F4)."""
    def new_ops():
        ops = []
        return ops, (lambda code: ops.append(('raw', code))), \
            (lambda rn, value: ops.append(('lit', rn, value)))

    # --- Wrapper (F3) ---
    ops, raw, lit = new_ops()
    lit(3, WIPE_PENDING)                      # mov.l WIPE_PENDING,r3
    raw(0x6000 | (0 << 8) | (3 << 4))         # mov.b @r3,r0   (Wipe-Pending-Maske)
    raw(0x2008)                               # tst r0,r0
    ops.append(('br', 'bt', 'normal'))        # 0 -> kein Einstieg, normal weiter
    if scene_check:
        raw(0x8400 | (3 << 4) | SCENE_LOW_OFF)    # mov.b @(8,r3),r0   (Szenen-Low-Byte)
        raw(0x8800 | SCENE_LOW_EXPECTED)          # cmp/eq #8,r0
        ops.append(('br', 'bf', 'normal'))
    lit(1, RAW_INPUT_2P)                      # mov.l RAW_INPUT_2P,r1
    raw(0x6001 | (0 << 8) | (1 << 4))         # mov.w @r1,r0
    lit(1, RAW_INPUT_1P)                      # mov.l RAW_INPUT_1P,r1
    raw(0x6001 | (1 << 8) | (1 << 4))         # mov.w @r1,r1
    raw(0x2009 | (0 << 8) | (1 << 4))         # and r1,r0   (aktiv-niedrig: 0 = einer haelt)
    lit(1, restore_addr)                      # mov.l RESTORE,r1  (-> fn_8c0ca038)
    raw(0xC800 | BUTTON_BIT)                  # tst #4,r0   (T=1 <=> A gehalten)
    ops.append(('br', 'bt', 'go'))
    raw(0x6008)                               # swap.b r0,r0
    raw(0xC800 | BUTTON_BIT)                  # tst #4,r0   (T=1 <=> B gehalten)
    ops.append(('br', 'bf', 'normal'))
    lit(1, POOL_BLOCK)                        # mov.l BSEL,r1  (-> fn_8c0699bc)
    ops.append(('label', 'go'))
    raw(0xE000)                               # mov #0,r0
    raw(0x2000 | (3 << 8) | (0 << 4))         # mov.b r0,@r3  (Wipe-Pending loeschen)
    raw(0x402B | (1 << 8))                    # jmp @r1
    raw(0x0009)                               # nop
    ops.append(('label', 'normal'))
    lit(1, FN_RESULT_TASK)                    # mov.l fn_8c06625c,r1
    raw(0x402B | (1 << 8))                    # jmp @r1
    raw(0x0009)                               # nop
    wrapper_ops = ops

    # --- BSEL (F4): "Leader bereits gewaehlt" fuer beide Seiten loeschen ---
    ops, raw, lit = new_ops()
    lit(1, TEAM0_FLAGS)                       # mov.l TEAM0_FLAGS,r1
    ops.append(('wlit', 2))                   # mov.w TEAM_STRIDE,r2
    for side in range(2):
        raw(0x6010)                           # mov.b @r1,r0
        raw(0xC900 | LEADER_CHOSEN_MASK)      # and #0xFD,r0
        raw(0x2100)                           # mov.b r0,@r1
        if side == 0:
            raw(0x312C)                       # add r2,r1
    lit(1, FN_VS_SCREEN)                      # mov.l fn_8c0699bc,r1
    raw(0x402B | (1 << 8))                    # jmp @r1
    raw(0x0009)                               # nop
    bsel_ops = ops

    def place(start, ops):
        addr, placed, labels = start, [], {}
        for op in ops:
            if op[0] == 'label':
                labels[op[1]] = addr
                continue
            placed.append((addr, op))
            addr += 2
        return placed, labels, addr

    w_placed, w_labels, w_end = place(CAVE, wrapper_ops)
    if w_end > CAVE_CODE_END:
        sys.exit('Wrapper-Code passt nicht in die Codecave (%#x > %#x)' % (w_end, CAVE_CODE_END))
    b_placed, b_labels, b_end = place(POOL_BLOCK, bsel_ops)

    pool = (b_end + 3) & ~3
    slots = {}
    for _, op in w_placed + b_placed:
        if op[0] == 'lit' and op[2] not in slots:
            slots[op[2]] = pool + 4 * len(slots)
    stride_addr = pool + 4 * len(slots)
    if stride_addr + 2 > POOL_END:
        sys.exit('Literal-Pool passt nicht in F4')

    chunks = []
    for placed, labels in ((w_placed, w_labels), (b_placed, b_labels)):
        for a, op in placed:
            if op[0] == 'raw':
                code = op[1]
            elif op[0] == 'lit':
                code = enc_movl_pc(op[1], a, slots[op[2]])
            elif op[0] == 'wlit':
                disp = (stride_addr - (a + 4)) // 2
                assert 0 <= disp <= 255, disp
                code = 0x9000 | (op[1] << 8) | disp
            else:
                code = enc_bf(a, labels[op[2]])
                if op[1] == 'bt':
                    code ^= 0x0200            # 0x8Bxx (bf) -> 0x89xx (bt)
            chunks.append((a, struct.pack('<H', code)))
    if pool != b_end:
        chunks.append((b_end, struct.pack('<H', 0x0009)))
    for value, a in slots.items():
        chunks.append((a, struct.pack('<I', value)))
    chunks.append((stride_addr, struct.pack('<H', TEAM_STRIDE)))
    return chunks


def build_twin():
    """SAVE, RESTORE, Literale und Puffer fuer den Zwilling. Liefert (blob, save, restore)."""
    def body(restore):
        code = []
        code.append(('lit', 1, 'team'))               # mov.l TEAM0_ORDER,r1
        code.append(('lit', 2, 'bak'))                # mov.l BACKUP,r2
        code.append(('raw', 0xE302))                  # mov #2,r3
        code.append(('label', 'loop'))
        if restore:
            code.append(('raw', 0x6022))              # mov.l @r2,r0
            code.append(('raw', 0x2102))              # mov.l r0,@r1
        else:
            code.append(('raw', 0x6012))              # mov.l @r1,r0
            code.append(('raw', 0x2202))              # mov.l r0,@r2
        code.append(('raw', 0x6513))                  # mov r1,r5
        code.append(('raw', 0x7500 | (POS_FROM_ORDER // 2)))   # add #114,r5
        code.append(('raw', 0x7500 | (POS_FROM_ORDER // 2)))   # add #114,r5
        for n in range(3):
            if restore:
                code.append(('raw', 0x8400 | (2 << 4) | (4 + n)))   # mov.b @(4+n,r2),r0
                code.append(('raw', 0x2500))                        # mov.b r0,@r5
            else:
                code.append(('raw', 0x6050))                        # mov.b @r5,r0
                code.append(('raw', 0x8000 | (2 << 4) | (4 + n)))   # mov.b r0,@(4+n,r2)
            if n != 2:
                code.append(('raw', 0x7500 | BLOCK_STRIDE))         # add #32,r5
        code.append(('raw', 0x7208))                  # add #8,r2
        code.append(('wlit', 0, 'stride'))            # mov.w TEAM_STRIDE,r0
        code.append(('raw', 0x310C))                  # add r0,r1
        code.append(('raw', 0x4310))                  # dt r3
        code.append(('bf', 'loop'))
        code.append(('lit', 1, 'combat'))             # mov.l fn_8c0ca038,r1
        code.append(('raw', 0x412B))                  # jmp @r1
        code.append(('raw', 0x0009))                  # nop
        return code

    assert POS_FROM_ORDER % 2 == 0 and POS_FROM_ORDER // 2 <= 127
    save_ops, restore_ops = body(False), body(True)
    save_addr = TWIN
    restore_addr = save_addr + 2 * sum(1 for op in save_ops if op[0] != 'label')
    code_end = restore_addr + 2 * sum(1 for op in restore_ops if op[0] != 'label')
    stride_addr = code_end                            # 2-Byte-Literal
    pool = (stride_addr + 2 + 3) & ~3
    slots = {'team': pool, 'bak': pool + 4, 'combat': pool + 8}
    backup = pool + 12
    end = backup + len(BACKUP_DEFAULT)
    if end > TWIN_END:
        sys.exit('SAVE/RESTORE passen nicht in den Zwilling')
    values = {'team': TEAM0_ORDER, 'bak': backup, 'combat': FN_COMBAT}

    blob = bytearray(end - TWIN)

    def emit(addr, code):
        struct.pack_into('<H', blob, addr - TWIN, code)

    for start, ops in ((save_addr, save_ops), (restore_addr, restore_ops)):
        addr, labels = start, {}
        for op in ops:
            if op[0] == 'label':
                labels[op[1]] = addr
                continue
            if op[0] == 'raw':
                code = op[1]
            elif op[0] == 'lit':
                code = enc_movl_pc(op[1], addr, slots[op[2]])
            elif op[0] == 'wlit':
                disp = (stride_addr - (addr + 4)) // 2
                assert 0 <= disp <= 255, disp
                code = 0x9000 | (op[1] << 8) | disp
            else:
                code = enc_bf(addr, labels[op[1]])
            emit(addr, code)
            addr += 2
    emit(stride_addr, TEAM_STRIDE)
    if pool != stride_addr + 2:
        emit(stride_addr + 2, 0x0009)
    for name, addr in slots.items():
        struct.pack_into('<I', blob, addr - TWIN, values[name])
    blob[backup - TWIN:end - TWIN] = BACKUP_DEFAULT
    return bytes(blob), save_addr, restore_addr


def build_patch(data, scene_check):
    orig = bytes(data)
    patched = bytearray(data)

    def u16(addr):
        return struct.unpack_from('<H', orig, off(addr))[0]

    def u32(addr):
        return struct.unpack_from('<I', orig, off(addr))[0]

    for addr, code in [(ANCHOR_BF_ADDR, ANCHOR_BF_CODE), (POOL_ANCHOR_BF_ADDR, POOL_ANCHOR_BF_CODE)]:
        if u16(addr) != code:
            sys.exit('fmem1 unerwartet: Anker-bf bei %#x ist %#06x' % (addr, u16(addr)))
    for addr, value in LIVE_LITERALS:
        if u32(addr) != value:
            sys.exit('fmem1 unerwartet: lebendes Literal bei %#x ist %#x' % (addr, u32(addr)))
    for addr in CALLBACK_LITERALS:
        if u32(addr) != FN_RESULT_TASK:
            sys.exit('fmem1 unerwartet: Literal bei %#x ist %#x' % (addr, u32(addr)))
    # Vollstaendigkeit: es darf keinen weiteren 4-Byte-Verweis auf fn_8c06625c geben.
    needle = struct.pack('<I', FN_RESULT_TASK)
    found, pos = [], orig.find(needle)
    while pos != -1:
        found.append(BASE + pos)
        pos = orig.find(needle, pos + 1)
    if sorted(found) != sorted(CALLBACK_LITERALS):
        sys.exit('fmem1 unerwartet: Verweise auf fn_8c06625c: %s' % [hex(a) for a in found])

    # Zwilling fn_8c0661bc: Original-Kopf pruefen und nochmals sicherstellen, dass nichts
    # im ROM auf irgendeine Adresse darin zeigt.
    if u16(TWIN) != TWIN_FIRST_WORD or u32(MATCH_START_LITERAL) != FN_COMBAT:
        sys.exit('fmem1 unerwartet: Zwilling/Match-Start-Literal stimmen nicht')
    for addr in range(TWIN, TWIN_END, 2):
        if orig.find(struct.pack('<I', addr)) != -1:
            sys.exit('fmem1 unerwartet: roher Zeiger auf %#x im Zwilling' % addr)

    twin_blob, save_addr, restore_addr = build_twin()
    patched[off(TWIN):off(TWIN) + len(twin_blob)] = twin_blob
    struct.pack_into('<I', patched, off(MATCH_START_LITERAL), save_addr)
    for addr, blob in build_wrapper(scene_check, restore_addr):
        patched[off(addr):off(addr) + len(blob)] = blob
    for addr in CALLBACK_LITERALS:
        struct.pack_into('<I', patched, off(addr), CAVE)

    for addr, value in LIVE_LITERALS:
        assert struct.unpack_from('<I', patched, off(addr))[0] == value, hex(addr)
    return patched


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--dec', type=Path, default=ROOT / 'decrypted/ax3201p01.fmem1.dec')
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--no-scene-check', action='store_true',
                    help='Rematch nicht auf Szene 0x0308 beschraenken (nur Diagnose)')
    args = ap.parse_args()

    data = bytearray(args.dec.read_bytes())
    patched = build_patch(data, not args.no_scene_check)

    (args.out / 'dec').mkdir(parents=True, exist_ok=True)
    (args.out / 'rom').mkdir(parents=True, exist_ok=True)
    (args.out / 'dec/ax3201p01.fmem1.dec').write_bytes(bytes(patched))
    (args.out / 'kofxi_payload.bin').write_bytes(bytes(patched[PAYLOAD_OFF:PAYLOAD_OFF + PAYLOAD_LEN]))

    from aw_crypto import AWCrypto
    crypto = AWCrypto(KEY)
    enc = bytes(crypto.encrypt_buffer(bytes(patched)))
    (args.out / 'rom/ax3201p01.fmem1').write_bytes(enc)
    if bytes(crypto.decrypt_buffer(enc)) != bytes(patched):
        sys.exit('Hin- und Rueckweg der Verschluesselung reproduziert die fmem1 nicht')

    orig = args.dec.read_bytes()
    diff = [i for i in range(len(orig)) if orig[i] != patched[i]]
    print('A+Start -> %#x, B+Start -> %#x, Szenen-Check: %s' % (FN_COMBAT, FN_VS_SCREEN, not args.no_scene_check))
    print('geaenderte Bytes: %d in %#x..%#x' % (len(diff), BASE + diff[0], BASE + diff[-1]))
    print('Hin- und Rueckweg OK')


if __name__ == '__main__':
    main()
