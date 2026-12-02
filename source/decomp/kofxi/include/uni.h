#ifndef KOFXI_UNI_H
#define KOFXI_UNI_H
#include <stdint.h>

/* Scene transition word stores, independently of scene dispatch policy. */
void uni_8c0950cc(uint32_t next_scene);
uint32_t uni_8c0a39c8(void);
uint32_t uni_8c0a3af0(void);
uint32_t uni_8c0a3b50(void);
uint32_t uni_8c0eb008(uint32_t value);
uint32_t uni_8c0eb054(uint32_t value);
void uni_8c0cecec(void);
void uni_8c0ced80(void);
uint32_t uni_8c0cd84c(void);
void uni_8c0cee14(uint32_t side);
void uni_8c0ceec4(uint32_t side);
void uni_8c095732(uint32_t side);
void uni_8c0cec4a(uint32_t side);
void uni_8c095814(void);
void uni_8c095568(void);
void uni_8c095718(uint32_t side);
void uni_8c095600(void);
void uni_8c095668(void);
void uni_8c079b32(uint32_t callback, uint32_t task);
void uni_8c079b50(uint32_t task);
void uni_8c0cec3c(uint32_t side);
void uni_8c0cd9c4(uint32_t task);
void uni_8c022bc8(uint32_t destination, uint32_t value, uint32_t count);
void uni_8c079850(void);
/* 0x8C08D170: returns FR0; mutates a per-row/type/lane byte counter.
 * Semantic contract restricted to single precision FPSCR PR=SZ=0. */
/* Stages of 8C08D170 shared with the CPU adapter; preserve access ordering. */
uint32_t uni_creation_offset_row(uint32_t descriptor, uint32_t type);
uint32_t uni_creation_counter_take(uint32_t address);
float uni_creation_offset_factor(void);
float uni_creation_offset_base(uint32_t row, uint32_t type);
float uni_creation_offset_scale(uint32_t old, float factor);
float uni_creation_offset_combine(uint32_t lane, float base, float offset);
float uni_8c08d170(uint32_t descriptor, uint32_t selector);
/* Original ABI r4=selector (low u16), r5=flags, result r0. */
/* 0x8C0BC8E8 | uni_select_script_section | verified */
uint32_t uni_select_script_section(uint32_t selector, uint32_t flags);
/* Original ABI r4=selector (low u16), r5=flags, r6=entry, result r0. */
/* 0x8C096016 | uni_resolve_script_entry | verified */
uint32_t uni_resolve_script_entry(uint32_t selector, uint32_t flags, uint32_t entry);
/* 0x8C0825E4: r4=animation (low u16), r5=animation state guest address. */
/* 0x8C0825E4 | uni_request_animation | verified */
uint32_t uni_request_animation(uint32_t animation, uint32_t state);
/* 0x8C097E38: one operand word copied to object+0xF2; returns 1. */
uint32_t uni_script_a000(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C097E5A: r4=operand pointer, r5=object, r6=unused context. */
/* 0x8C097E5A | uni_script_a001 | verified */
uint32_t uni_script_a001(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09879C | uni_script_a010 | verified (256 gate-byte cases) */
uint32_t uni_script_a010(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C098912 | uni_script_a015 | verified (65536 low words x 256 state bytes) */
uint32_t uni_script_a015(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C0989DE | uni_script_a01a | verified against SH-4 comparator */
uint32_t uni_script_a01a(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C097D08: leaf helper of Sec4 A01B. */
uint32_t uni_8c097d08(uint32_t object, uint32_t value);
/* 0x8C098A54 | uni_script_a01b | lifted */
uint32_t uni_script_a01b(uint32_t operands, uint32_t object, uint32_t context);

/* 0x8C098094 | uni_script_a006 | lifted */
uint32_t uni_script_a006(uint32_t operands, uint32_t object, uint32_t context);

/* 0x8C0980CE | uni_script_a007 | lifted */
uint32_t uni_script_a007(uint32_t operands, uint32_t object, uint32_t context);

/* 0x8C098160 | uni_script_a00a | lifted */
uint32_t uni_script_a00a(uint32_t operands, uint32_t object, uint32_t context);

/* 0x8C098510 | uni_script_a00d | lifted */
uint32_t uni_script_a00d(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C098AAE | uni_script_a01c | lifted */
uint32_t uni_script_a01c(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C098E20 / 0x8C099450: threshold-gated callers of 0x8C097D08. */
uint32_t uni_script_a024(uint32_t operands, uint32_t object, uint32_t context);
uint32_t uni_script_a02c(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09BE06 | uni_script_a06a | lifted */
uint32_t uni_script_a06a(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09BE64 | uni_script_a06b | lifted */
uint32_t uni_script_a06b(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09CC98 | uni_script_a080 | lifted */
uint32_t uni_script_a080(uint32_t operands, uint32_t object, uint32_t context);
typedef uint32_t (*UniSec4Invoke)(void *context, uint32_t target,
    unsigned argument_count, uint32_t r4, uint32_t r5, uint32_t r6);
/* Additional call arguments, in SH-4 ABI order: r4..r7 then stack words.
 * The callback must consume/copy the array synchronously. Existing callers
 * may leave invoke_many null; the dispatcher then retains original handlers. */
typedef uint32_t (*UniSec4InvokeMany)(void *context, uint32_t target,
    unsigned argument_count, const uint32_t *arguments);
/* Register file of a body transcribed by scripts/uni_transcode.py. The body reads and writes it
 * directly and hands the same pointer to the bridge for every guest call, so the callee runs on
 * the caller's own register file and stack - including argument registers such as r0..r3 that the
 * original passes outside the standard four, and the pushed fifth argument at r[15]. */
typedef struct UniSec4Regs {
    uint32_t r[16];
    uint32_t t;
    uint32_t macl;
    uint32_t mach;
    uint32_t pr;
    /* Cycle charges the generated unit makes explicit (branches, calls and returns). The runtime
     * override adds them to the Ctx, and the state-driver harness checks them against the native
     * run, because the translated baseline pays exactly these and no others. */
    uint32_t cycles;
    /* Destination of the body's `rts`, i.e. the value of pr at the return. An override compares it
     * with the entry pr: when they differ the original returned somewhere other than its caller,
     * which the runtime models as a non-local return instead of a plain C return. */
    uint32_t pc;
} UniSec4Regs;

typedef uint32_t (*UniSec4InvokeRegs)(void *context, uint32_t target, UniSec4Regs *regs);

/* Optional. Transcribed bodies hand their interrupt polls to the runtime through this: the
 * implementation must set the guest pc to the poll site, publish the cycles the body has accumulated
 * so far into the live counter and then deliver the interrupt if it is due - the three things the
 * generated code does at each poll (`c.pc = <site>; ... deliver_irq(c, m);`). A poll that resumes the
 * guest at a stale pc corrupts the interrupt epilogue, so the pc is not optional. */
typedef void (*UniSec4Poll)(void *context, uint32_t poll_pc, UniSec4Regs *regs);

typedef struct UniSec4Calls {
    UniSec4Invoke invoke;
    void *context;
    UniSec4InvokeMany invoke_many;
    /* Optional caller-owned 16-byte guest frame; zero retains dispatcher bridge. */
    uint32_t transform_scratch;
    /* Optional 16-byte action lookup frame; zero retains native lookup. */
    uint32_t action_scratch;
    /* Optional. When non-null, transcribed bodies dispatch guest calls through it: the callee runs
     * on `regs` with `regs->pr` as its return address and `regs->r[15]` as its stack pointer, which
     * is what an inline call would do. Bodies that need a different bridge must not be transcribed. */
    UniSec4InvokeRegs invoke_regs;
    /* Optional. See UniSec4Poll: null means the body skips its polls, which is what a bare
     * differential harness (no interrupt model) does. */
    UniSec4Poll poll;
    /* Required guest address of the outgoing 0C6338 stack block for semantic
     * 0x8C0824B8; caller supplies the actual frame address and alignment. */
    uint32_t resource_dispatch_scratch;
} UniSec4Calls;

/* 0x8C099684 | uni_script_a031 | lifted */
uint32_t uni_script_a031(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls);
/* 0x8C0997CC | uni_script_a033 | lifted */
uint32_t uni_script_a033(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09A126 | uni_script_a042 | lifted */
uint32_t uni_script_a042(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C099846 | uni_script_a034 | lifted */
uint32_t uni_script_a034(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C099886 | uni_script_a035 | lifted */
uint32_t uni_script_a035(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C098D44 | uni_script_a022 | lifted */
uint32_t uni_script_a022(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09C8F8 | uni_script_a078 | lifted */
uint32_t uni_script_a078(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C0D04B0 | uni_8c0d04b0 | lifted */
uint32_t uni_8c0d04b0(uint32_t descriptor, uint32_t selector);
/* 0x8C0D0514 | uni_8c0d0514 | lifted */
uint32_t uni_8c0d0514(uint32_t descriptor, uint32_t selector);
/* 0x8C0995EE | uni_script_a02f | lifted */
uint32_t uni_script_a02f(uint32_t operands, uint32_t object, uint32_t context);
extern uint32_t uni_script_a02f_cycles;
extern uint32_t uni_8c0d0514_cycles;
/* 0x8C098B8A | uni_script_a01e | lifted */
uint32_t uni_script_a01e(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C098CD6 | uni_script_a021 | lifted */
uint32_t uni_script_a021(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C099E34 | uni_script_a03f | lifted */
uint32_t uni_script_a03f(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09D8E8 | uni_script_a093 | lifted */
uint32_t uni_script_a093(uint32_t operands, uint32_t object, uint32_t context);
extern uint32_t uni_script_a03f_cycles;
extern uint32_t uni_script_a093_cycles;
/* 0x8C09B860 | uni_script_a060 | lifted */
uint32_t uni_script_a060(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09B892 | uni_script_a061 | lifted */
uint32_t uni_script_a061(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09A92C | uni_script_a04d | lifted */
uint32_t uni_script_a04d(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C099A48 | uni_script_a03a | lifted */
uint32_t uni_script_a03a(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls);
extern uint32_t uni_script_a031_cycles;
extern uint32_t uni_script_a03a_cycles;
/* 0x8C0987CC | uni_script_a011 | lifted */
uint32_t uni_script_a011(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09811A | uni_script_a009 | lifted */
uint32_t uni_script_a009(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09C6B8 | uni_script_a075 | lifted */
uint32_t uni_script_a075(uint32_t operands, uint32_t object, uint32_t context);
extern uint32_t uni_script_a075_cycles;
/* Object cleanup loop; six 27D598 pointers must name RAM records.
 * 0A0648 and 01CFA8 remain explicit original dependencies. */
void uni_8c0a0906(const UniSec4Calls *calls);
void uni_8c0a082e(uint32_t kind, uint32_t index, const UniSec4Calls *calls);
uint32_t uni_8c01cfa8(uint32_t resource, const UniSec4Calls *calls);
/* RAM semantics only: native SR interrupt-mask save/set/restore excluded. */
uint32_t uni_8c031eb0(uint32_t request, const UniSec4Calls *calls);
/* Fixed 20-byte path of 0FC500, not its arbitrary jump-table domain. */
void uni_request_copy20(uint32_t destination, uint32_t source);
uint32_t uni_8c055784(uint32_t entry, const UniSec4Calls *calls);
/* Stages of 0x8C055784 for an adapter that delegates the payload copy once to the
 * original 0x8C0FC7E0; two copies over overlapping buffers are not idempotent. The stages
 * return the values they already read so an adapter can rebuild the CPU context without
 * adding accesses the original never made. */
uint32_t uni_8c055784_begin(uint32_t entry, uint32_t *destination, uint32_t *system_out,
    uint32_t *pending_out);
uint32_t uni_8c055784_finish(uint32_t entry, uint32_t *system_out, uint32_t *count_out);
/* scratch names a caller-owned private guest byte used by original 04BE14.
 * Requires invoke_many through its composed sender. RAM effects only;
 * native SR masking is not implemented by this body. */
uint32_t uni_8c04b3d4(uint32_t scratch, const UniSec4Calls *calls);
/* 0x8C075A2C: state driver of the actor update (296 bytes). Resolves the descriptor at actor+0x10,
 * takes a 2-bit index from descriptor+0xDC, asks 0x8C0A377A for the record and, while the
 * record's flag word at +0x498 keeps 0x08000000 and its action word at +0xEC is zero, refreshes
 * the +0xE4/+0xE8 pair through 0x8C0A4A38 and 0x8C0BCA62. It then clears 0x08000000, publishes
 * +0xE8 as +0xF0, runs the state update 0x8C06E3A8, calls 0x8C076870, stores the current action
 * word in the 0x8C27CD94 table at index*504 and, depending on 0x8C0A4410/0x8C0A42C8, writes
 * +0xF4 or +0xF0 and runs the state update again before 0x8C075952 closes the pass. */
uint32_t uni_8c075a2c(uint32_t actor, const UniSec4Calls *calls);
/* 0x8C0A42C8: two-bit selector into the 0x8C27CBB6 table with a 504-byte stride; returns the
 * sign-extended word stored there. The driver of the actor state (0x8C075A2C) uses it to read the
 * per-bank action word. */
uint32_t uni_8c0a42c8(uint32_t descriptor);
/* 0x8C0A4410: action dispatcher over a table of guest entry points. It picks the table and its
 * entry count from two flag words (actor+0x494 bit 0 -> 6 entries at 0x8C12B450, else
 * actor+0x48C bit 0x00020000 -> 8 at 0x8C12B430, else 21 at 0x8C12B3DC), then for each index
 * stores the index byte at 0x8C3599C0, reads the entry and calls it with the actor. A 16-bit
 * status of -1 continues the loop; anything else is returned sign-extended, and exhausting the
 * table returns 0xFFFFFFFF. */
uint32_t uni_8c0a4410(uint32_t actor, const UniSec4Calls *calls);
/* 0x8C075952: thin wrapper the state driver and the action dispatcher end with. It only saves pr,
 * stashes the actor and calls 0x8C0DC6B4(actor), returning that call's result. */
uint32_t uni_8c075952(uint32_t actor, const UniSec4Calls *calls);
/* 0x8C0A377A: index helper of the state tables. Two fields of the argument select a bank and a
 * slot (bits 2..3 and 4..5), and it returns the word at 0x8C27CC0C + bank*504 + slot*4. */
uint32_t uni_8c0a377a(uint32_t descriptor);
/* 0x8C0A4A38: same two field selection, but the table is 0x8C27CCA0 with a 32-byte slot stride and
 * it returns the sign-extended byte at offset +1 of the selected entry. */
uint32_t uni_8c0a4a38(uint32_t descriptor);
/* 0x8C0BCA62: takes the low 16 bits of the argument as an index into the signed byte table at
 * 0x8C35B058, then returns 0x8C35B1D8 + (byte & 0xFF) * 152, i.e. a pointer into the per-index
 * blocks. */
uint32_t uni_8c0bca62(uint32_t selector);
/* 0x8C06E3A8: state update with the commit at 0x8C06E538, driven by 0x8C075A2C. Transcribed
 * from the generated unit (scripts/uni_transcode.py): registers are locals, guest memory goes
 * through hal_mem_* and calls go through the bridge. Contract: sp is the guest stack pointer on
 * entry, so a pushed fifth argument is a read of sp; the body does not model cycles or IRQs,
 * which the runtime adapter owns. */
uint32_t uni_8c06e3a8(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C076870 (378 B): transcribed from the generated unit by scripts/uni_transcode.py under the same
 * contract as uni_8c06e3a8: sp is the guest stack pointer on entry, calls go through the bridge,
 * and the body does not model cycles or IRQs. */
uint32_t uni_8c076870(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0B6388 (176 B): transcribed from the generated unit by scripts/uni_transcode.py under the same
 * contract as uni_8c06e3a8: sp is the guest stack pointer on entry, calls go through the bridge,
 * and the body does not model cycles or IRQs. */
/* 0x8C0DC6B4: transcribed from the generated unit by scripts/uni_transcode.py under the same
 * contract as uni_8c06e3a8: sp is the guest stack pointer on entry, calls go through the bridge,
 * and the body does not model cycles or IRQs. */
uint32_t uni_8c0dc6b4(UniSec4Regs *regs, const UniSec4Calls *calls);
/* Requires invoke_many for the five-argument original transfer call. */
uint32_t uni_8c05567c(const UniSec4Calls *calls);
/* Stages of 0x8C05567C for an adapter that owns the five-argument stack argument, the cycles
 * and the registers; the stages keep the original's interleaved system-pointer reads and report
 * the branch charges they imply. `queued` distinguishes an empty queue from a successful call. */
uint32_t uni_8c05567c_begin(const UniSec4Calls *calls, uint32_t *queued, uint32_t *parity_cycles);
uint32_t uni_8c05567c_finish(const UniSec4Calls *calls, uint32_t *branch_cycles);
void uni_8c0556f0(const UniSec4Calls *calls);
/* Stages of 0x8C0556F0 for an adapter that owns the critical section (SR mask), the clearing
 * loop and its per-iteration interrupt polls. */
void uni_8c0556f0_begin(const UniSec4Calls *calls);
uint32_t uni_8c0556f0_count(void);
uint32_t uni_8c0556f0_record(uint32_t index);
void uni_8c0556f0_finish(void);
/* Partial creation helpers, ABI-ordered arguments. Requires both callbacks.
 * No native allocator/update implementation is claimed by these bodies. */
/* Heap body: bounded size/list differential verified; no runtime ABI proof. */
uint32_t uni_heap_word_read(uint32_t address);
void uni_heap_word_write(uint32_t address, uint32_t value);
uint32_t uni_8c079cd8(uint32_t size);
uint32_t uni_task_byte_read(uint32_t address);
void uni_task_byte_write(uint32_t address, uint32_t value);
void uni_8c022be0(uint32_t destination, uint32_t value, uint32_t count);
uint32_t uni_8c0fc9f4(uint32_t destination, uint32_t source, uint32_t count);
/* Shared pool access stages; indices retain guest arithmetic semantics. */
uint32_t uni_task_pool_index_read(void);
void uni_task_pool_index_write(uint32_t index);
uint32_t uni_task_pool_slot_read(uint32_t index);
void uni_task_pool_slot_write(uint32_t index, uint32_t task);
uint32_t uni_8c079c7c(void);
void uni_8c079cb4(uint32_t task);
/* Scheduler creation semantics verified on controlled pool/heap fixtures;
 * full ABI/cycles/runtime integration remain open. */
uint32_t uni_8c079918(const uint32_t arguments[5], const UniSec4Calls *calls);
/* Dispatcher body: caller owns 16-byte guest scratch; handoff verified,
 * non-type1 callback semantics remain native. */
uint32_t uni_8c084e28(const uint32_t arguments[5], uint32_t scratch,
    const UniSec4Calls *calls);
uint32_t uni_8c084e96(uint32_t vector, uint32_t record, uint32_t mode);
uint32_t uni_8c08da18(uint32_t record);
uint32_t uni_8c08daae(uint32_t destination, uint32_t source);
uint32_t uni_8c0cf0d8(uint32_t descriptor);
uint32_t uni_8c0cf110(uint32_t record, uint32_t selector);
void uni_8c08408c(uint32_t actor);
void uni_8c0854e0(uint32_t record);
uint32_t uni_8c08d9c8(uint32_t records, uint32_t count);
void uni_8c082330(uint32_t record);
void uni_8c0823c0(uint32_t record);
void uni_8c0b18f4(uint32_t actor);
void uni_8c07f328(uint32_t actor);
void uni_8c0aae3e(uint32_t actor);
void uni_8c0aaeac(uint32_t actor);
void uni_8c079474(uint32_t actor);
void uni_8c0e23bc(uint32_t actor);
void uni_8c095b80(uint32_t actor);
void uni_8c079108(uint32_t actor);
void uni_8c0849a0(uint32_t record);
void uni_8c0dc5dc(uint32_t actor);
void uni_8c0c5fe0(uint32_t actor);
/* Configuration body recovered from ASM; all initialization callees use C.
 * Controlled body differential passed; connected to C actor initialization. */
void uni_8c07961e(uint32_t descriptor, uint32_t selector, uint32_t actor,
    const UniSec4Calls *calls);
/* Actor initialization body; configuration uses recovered C. */
uint32_t uni_actor_init_read8(uint32_t address);
void uni_actor_init_write8(uint32_t address, uint32_t value);
uint32_t uni_actor_init_read16(uint32_t address);
void uni_actor_init_write16(uint32_t address, uint32_t value);
uint32_t uni_actor_init_read32(uint32_t address);
void uni_actor_init_write32(uint32_t address, uint32_t value);
void uni_8c0b0ccc(uint32_t context, uint32_t source, uint32_t flags,
    const UniSec4Calls *calls);
uint32_t uni_placement_orient_word(uint32_t raw, uint32_t positive);
void uni_8c0b1370(uint32_t actor, uint32_t source);
uint32_t uni_8c0b16d4(const uint32_t arguments[6], const UniSec4Calls *calls);
void uni_8c079e08(uint32_t data);
void uni_8c079a54(uint32_t task, const UniSec4Calls *calls);
uint32_t uni_projectile_slot_read(uint32_t side, uint32_t slot);
uint32_t uni_8c0b114c(uint32_t descriptor);
uint32_t uni_8c0b11a6(uint32_t descriptor);
/* Projectile allocation body: controlled differential passed; diagnostic bridge remains. */
uint32_t uni_8c0b13fc(const uint32_t arguments[7], const UniSec4Calls *calls);
void uni_8c095d36(uint32_t actor);
uint32_t uni_8c0a3836(uint32_t descriptor);
uint32_t uni_8c0bc976(uint32_t descriptor, uint32_t selector, uint32_t variant,
    uint32_t scratch);
void uni_8c0a5e94(uint32_t side, uint32_t increment);
uint32_t uni_8c0bd116(uint32_t descriptor, uint32_t selector, uint32_t variant, uint32_t action, uint32_t mode);
uint32_t uni_8c0bcc3a(uint32_t descriptor, uint32_t selector, uint32_t variant, uint32_t scratch);
void uni_8c079176(uint32_t actor, uint32_t action, const UniSec4Calls *calls);
uint32_t uni_8c0bc748(uint32_t selector);
uint32_t uni_8c0bc6d4(void);
uint32_t uni_8c0bc714(void);
uint32_t uni_8c0bc734(void);
uint32_t uni_8c0bd2ba(uint32_t selector, uint32_t entry);
uint32_t uni_8c0bcee8(uint32_t selector);
uint32_t uni_8c0bcf20(uint32_t selector, uint32_t entry);
uint32_t uni_8c0bcfee(uint32_t selector, uint32_t index, uint32_t field,
    const UniSec4Calls *calls);
void uni_8c06eae4(uint32_t actor, const UniSec4Calls *calls);
void uni_8c06eddc(uint32_t actor, const UniSec4Calls *calls);
uint32_t uni_8c0967f0(const uint32_t arguments[6], const UniSec4Calls *calls);
uint32_t uni_8c096ab0(const uint32_t arguments[7], const UniSec4Calls *calls);
uint32_t uni_script_a002(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls);
uint32_t uni_script_a003(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls);
/* 0x8C0991BE | uni_script_a029 | lifted body, dependencies explicit */
uint32_t uni_script_a029(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls);
uint32_t uni_8c08d738(uint32_t mode);
uint32_t uni_8c08d898(uint32_t object, const UniSec4Calls *calls);
/* 0x8C084A34 | A029 helper; zero-count result is undefined (caller ignores r0) */
uint32_t uni_8c084a34(uint32_t record);
/* Subhelpers of 0x8C0965A4, reached while executing A029. */
uint32_t uni_8c0966b2(uint32_t pair);
uint32_t uni_8c096722(uint32_t pair);
uint32_t uni_8c09660a(uint32_t pair);
uint32_t uni_8c0965a4(uint32_t pair);
/* Sec10 record handlers: r4=cursor, r5=record, r6=mode; r0=bytes consumed. */
/* 0x8C084E7C | uni_sec10_record_nop | lifted */
uint32_t uni_sec10_record_nop(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C084E96 | uni_sec10_record_type0_w0 | lifted */
uint32_t uni_sec10_record_type0_w0(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C084FA4 | uni_sec10_record_type3_w0 | lifted */
uint32_t uni_sec10_record_type3_w0(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C084EF0 | uni_sec10_record_type1_w0 | lifted */
uint32_t uni_sec10_record_type1_w0(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C085000 | uni_sec10_record_type1_w2 | lifted */
uint32_t uni_sec10_record_type1_w2(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C085160 | uni_sec10_record_type1_w4 | lifted */
uint32_t uni_sec10_record_type1_w4(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C0852A2 | uni_sec10_record_type1_w6 | lifted */
uint32_t uni_sec10_record_type1_w6(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C084F4A | uni_sec10_record_type2_w0 | lifted */
uint32_t uni_sec10_record_type2_w0(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C08506C | uni_sec10_record_type2_w2 | lifted */
uint32_t uni_sec10_record_type2_w2(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C085234 | uni_sec10_record_type2_w4 | lifted */
uint32_t uni_sec10_record_type2_w4(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C0853D6 | uni_sec10_record_type2_w6 | lifted */
uint32_t uni_sec10_record_type2_w6(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C0850D0 | uni_sec10_record_type3_w4 | lifted */
uint32_t uni_sec10_record_type3_w4(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C08544C | uni_sec10_record_type3_w6 | lifted */
uint32_t uni_sec10_record_type3_w6(uint32_t cursor, uint32_t record, uint32_t mode);
/* 0x8C095FD6: r4=object. Leaf helper of A028; r0 at rts is a leftover 0x404. */
/* 0x8C095FD6 | uni_object_commit_script_slot | lifted */
uint32_t uni_object_commit_script_slot(uint32_t object);
/* 0x8C099166: r4=operand pointer, r5=object, r6=unused context. */
/* 0x8C099166 | uni_script_a028 | verified against original SH-4 */
uint32_t uni_script_a028(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C09B6FC | uni_script_a05c | verified (768 gate/pointer cases) */
uint32_t uni_script_a05c(uint32_t operands, uint32_t object, uint32_t context);
/* 0x8C0B1370: r4=destination, r5=source. Leaf of the Sec4 interpreter. */
/* 0x8C0B1370 | uni_place_object_from_source | lifted */
uint32_t uni_place_object_from_source(uint32_t destination, uint32_t source);
/* Callee del forwarding Sec4 que sigue sin retorno en el arnés. */
uint32_t uni_extern_8c079a54(uint32_t a);
/* Traza opcional del selector de escena (0x8C0CD84C); la rellena la sonda. */
extern void (*kofxi_scene_selector_trace)(uint32_t selected, uint32_t activity,
    uint32_t combined, uint32_t side_bits, uint32_t range);
/* Traza opcional de la carga de animación (0x8C079176); la rellena la sonda. */
extern void (*kofxi_anim_load_trace)(uint32_t actor, uint32_t action, uint32_t table,
    uint32_t descriptor, uint32_t selector, uint32_t variant);
/* Traza opcional del lector de Sec4 (0x8C0BCC3A); la rellena la sonda UNI. */
extern void (*kofxi_sec4_lookup_trace)(uint32_t descriptor, uint32_t selector,
    uint32_t variant, uint32_t scratch_descriptor, uint32_t scratch_base,
    uint32_t scratch_row, uint32_t result, uint32_t entries);
/* 0x8C096792: r4=object. Resolvedor del interprete de Sec4. */
/* 0x8C096792 | uni_interp_resolve_slot | verified (dominio observado de +0xDC) */
uint32_t uni_interp_resolve_slot(uint32_t object);
extern uint32_t uni_interp_resolve_slot_cycles;
extern uint32_t uni_8c0a3806_cycles;
/* 0x8C0BC976: r4=flags, r5=selector (low u16), r6=index (low u8). */
/* 0x8C0BC976 | uni_select_table_entry | lifted */
uint32_t uni_select_table_entry(uint32_t flags, uint32_t selector, uint32_t index);
/* 0x8C0B1788: r4=object. Reenvio del interprete de Sec4. */
/* 0x8C0B1788 | uni_interp_forward_object | lifted (callee no termina; sin verificar) */
uint32_t uni_interp_forward_object(uint32_t object);
/* 0x8C096074 | intérprete Sec4; r4=contexto de fighter (actor en +0x10). */
uint32_t uni_interpret_sec4(uint32_t context, const UniSec4Calls *calls);

/* Animation/contact API; overlapping original functions use wrappers. */
/* 0x8C095FD6 | uni_restart_saved_script | verified against SH-4 comparator (256 flag bytes x 4 cursors) */
uint32_t uni_restart_saved_script(uint32_t object);
/* Normal-attack selection dependencies; original ABI uses guest addresses.
 * Verified against original SH-4. External parameters are not labelled Sec3.
 */
uint32_t uni_select_external_parameters(uint32_t selector);
uint32_t uni_resolve_external_parameter(uint32_t selector, uint32_t index);
uint32_t uni_opponent_side(uint32_t side);
uint32_t uni_descriptor_opponent_side(uint32_t descriptor);
uint32_t uni_descriptor_fighter_context(uint32_t descriptor);
/* 0x8C0A3806 | uni_8c0a3806 | verified */
uint32_t uni_8c0a3806(uint32_t descriptor);
/* 0x8C0D0C60 | uni_8c0d0c60 | direct table lookup */
uint32_t uni_8c0d0c60(uint32_t descriptor, uint32_t selector);
uint32_t uni_descriptor_opponent_context(uint32_t descriptor);
uint32_t uni_fighter_horizontal_distance(uint32_t descriptor);
uint32_t uni_normal_attack_is_far(uint32_t object, uint32_t buttons);
/* 0x8C0B4C86 | records an accepted collision pair into the two fighter queues. */
uint32_t uni_record_contact_pair(uint32_t attack_box, uint32_t defense_box);
/* 0x8C0A500C | signed combat parameter with descriptor-flag float scaling. */
uint32_t uni_combat_scaled_parameter(uint32_t selector, uint32_t flags,
    uint32_t record, uint32_t category);
float uni_combat_receiver_scale(uint32_t receiver_selector,
    uint32_t parameter_selector, uint32_t record_index);
float uni_combat_damage_bucket_scale(uint32_t receiver_selector);
/* 0x8C0A5378 | complete health-effect calculation, original 8-argument ABI. */
int32_t uni_combat_compute_damage_effect(uint32_t selector, uint32_t flags,
    uint32_t record, uint32_t receiver_selector, uint32_t parameter_selector,
    uint32_t parameter_flags, uint32_t record_index, uint32_t category);
/* Instruction-cycle companions; exclude interrupt/device execution. */
uint32_t uni_combat_scaled_parameter_cycles(uint32_t selector, uint32_t flags, uint32_t category);
/* 0x8C0A5A50: raw 32-bit resource value; callers may narrow to signed words. */
uint32_t uni_team_resource_raw(uint32_t side, uint32_t resource_index);
/* 0x8C0B6388: maps the action record's high nibble through a class table. */
uint32_t uni_action_classification(uint32_t selector, uint32_t variant, uint32_t action);
uint32_t uni_action_classification_cycles(uint32_t selector, uint32_t variant);
/* 0x8C07EE94: transition flags from current/target action classes. */
uint32_t uni_action_cancel_classification(uint32_t selector, uint32_t variant,
    uint32_t current_action, uint32_t target_action, uint32_t flags);
/* 0x8C07E94C: both resources must meet the candidate's computed costs. */
uint32_t uni_command_resources_available(uint32_t actor, uint32_t candidate);
uint32_t uni_combat_receiver_scale_cycles(uint32_t receiver_selector,
    uint32_t parameter_selector, uint32_t record_index);
uint32_t uni_combat_damage_bucket_scale_cycles(uint32_t receiver_selector);
int32_t uni_combat_compute_damage_effect_timed(uint32_t selector, uint32_t flags,
    uint32_t record, uint32_t receiver_selector, uint32_t parameter_selector,
    uint32_t parameter_flags, uint32_t record_index, uint32_t category, uint32_t *cycles);
typedef uint32_t (*UniActionCandidateInvoke)(void *context, uint32_t target,
    uint32_t actor, uint32_t callback_sp, uint32_t return_pc);
typedef uint32_t (*UniActionCandidateInvokeNested)(void *context, uint32_t target,
    uint32_t actor, uint32_t callback_sp, uint32_t return_pc,
    uint32_t r0, uint32_t r1, uint32_t r2, uint32_t r3);
typedef uint32_t (*UniActionCandidateInvokeAction)(void *context, uint32_t target,
    uint32_t actor, uint32_t callback_sp, uint32_t return_pc,
    uint32_t r0, uint32_t r1, uint32_t r2, uint32_t r3,
    uint32_t r5, uint32_t r6, uint32_t r7);
typedef struct UniActionCandidateCalls {
    UniActionCandidateInvoke invoke;
    void *context;
    UniActionCandidateInvokeNested invoke_nested;
    UniActionCandidateInvokeAction invoke_action;
} UniActionCandidateCalls;
/* 0x8C0A4410 | loops the active input-action predicate table until a candidate wins. */
int32_t uni_select_input_action(uint32_t actor, uint32_t frame_sp, uint32_t saved_pr,
    const UniActionCandidateCalls *calls);
/* 0x8C07794C | candidate leaf: tests actor+0x494 and consumes actor+0xF2. */
int32_t uni_action_candidate_consume_pending_f2(uint32_t actor);
/* 0x8C07799C | candidate leaf: tests actor+0x494 and consumes actor+0xF4. */
int32_t uni_action_candidate_consume_pending_f4(uint32_t actor);
/* 0x8C077A44 | input-command leaf; preserves the original guest helper call. */
int32_t uni_action_candidate_input_08000100(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C077A9C | gated input-command leaf calling guest 0x8C080D10. */
int32_t uni_action_candidate_input_080d10(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C0779EC | candidate in the 6-entry table; calls guest helper 0x8C080A6C. */
int32_t uni_action_candidate_input_080a6c(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C077BFC | candidate 8 in the 21-entry table; calls 0x8C080CD0. */
int32_t uni_action_candidate_input_080cd0(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C077C4E | candidate 9; calls 0x8C080842 and writes two actor bytes on success. */
int32_t uni_action_candidate_input_080842(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C077D82 | candidate 13 in the 21-entry table; calls 0x8C080DD0. */
int32_t uni_action_candidate_input_080dd0(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C077B92 | nested helper called by candidate 5 (0x8C077AF4) in the
 * 8-entry table; checks action 0x4E and the resolved state's low flags. */
int32_t uni_action_candidate_input_state_flags(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C077D12 | candidate 12; rejects +494 bit 0 and calls 0x8C080034. */
int32_t uni_action_candidate_input_080034(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C077CB6 | candidate 10 in the 21-entry table; calls 0x8C07FFD8. */
int32_t uni_action_candidate_input_07ffd8(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C077AF4 | candidate 5 in the 8-entry table; checks an action-state lookup. */
int32_t uni_action_candidate_input_state_94(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* 0x8C078768 | candidate 14: gated helper checks followed by actions 37/38. */
int32_t uni_action_candidate_input_078768(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls);
/* Research bridge for callees not yet lifted. Guest addresses remain u32.
 * invoke executes the target with the stated ABI arguments and returns r0;
 * it must preserve all original memory effects. No default/no-op bridge.
 */
typedef uint32_t (*UniAnimationInvoke)(void *context, uint32_t target,
    unsigned argument_count, uint32_t r4, uint32_t r5, uint32_t r6, uint32_t r7);
typedef struct UniAnimationCalls {
    UniAnimationInvoke invoke;
    void *context;
} UniAnimationCalls;
/* 0x8C082D78 | uni_decode_animation | verified for Ash anim80/81 fixtures.
 * 252 captured-record/state cases and 256 synthetic cases, with C callees.
 * Other callback types still require the explicit bridge and verification.
 * First seven arguments are the original ABI; calls supplies unresolved callees.
 */
uint32_t uni_decode_animation(uint32_t state, uint32_t section10,
    uint32_t descriptors, uint32_t first_extras, uint32_t boxes,
    uint32_t second_extras, uint32_t object, const UniAnimationCalls *calls);
uint32_t uni_extra_noop(uint32_t stream, uint32_t destination, uint32_t mode);
uint32_t uni_descriptor_noop(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C0840FA | uni_extra_multiply_parts | lifted
 * Exact modulo-32 products and independent logical truncation of low parts.
 * Semantic API only: excludes original stack/register side effects. */
uint32_t uni_extra_multiply_parts(uint32_t value, uint32_t factor);
/* 0x8C083C20 | uni_extra_scaled_pair_relative | lifted
 * Semantic API only; no runtime override until ABI/IRQ contract is verified. */
uint32_t uni_extra_scaled_pair_relative(uint32_t stream, uint32_t destination, uint32_t mode);
uint32_t uni_extra_reset_channel(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C083B9C | uni_extra_scaled_channel16 | verified */
uint32_t uni_extra_scaled_channel16(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C083AFC | uni_extra_scaled_pair16 | lifted */
uint32_t uni_extra_scaled_pair16(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C083A70 | uni_extra_scaled_channel256 | lifted */
uint32_t uni_extra_scaled_channel256(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C0839E8 | uni_extra_raw_channel16 | lifted */
uint32_t uni_extra_raw_channel16(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C083CF2 | uni_extra_flag4_channel16 | lifted */
uint32_t uni_extra_flag4_channel16(uint32_t stream, uint32_t destination, uint32_t mode);
/* Optional memory bridge carries the original instruction PC and access width.
 * Null retains the ordinary-RAM HAL contract. Both callbacks are required. */
typedef struct UniExtraMemory {
    void *context;
    uint32_t (*read)(void *context, uint32_t pc, uint32_t address, unsigned width);
    void (*write)(void *context, uint32_t pc, uint32_t address, uint32_t value, unsigned width);
    /* Optional untagged pair-store path, required by FPU bodies when SZ=1. */
    void (*write32_plain)(void *context, uint32_t address, uint32_t value);
    uint32_t (*read_plain)(void *context, uint32_t address, unsigned width);
    uint32_t (*read_fast)(void *context, uint32_t address, unsigned width);
} UniExtraMemory;
/* Final leaf of A029; exact register/stack contract. Requires read_fast and
 * tagged write callbacks. No runtime acceptance implied by the register API. */
/* 0x8C079230 | uni_a029_079230_regs | lifted */
uint32_t uni_a029_079230_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* Semantic ordinary-RAM entry for the existing A029 semantic caller. Preserves
 * external access order and r0, not guest stack/register/cycle/IRQ effects;
 * those remain the contract of uni_a029_079230_regs and its live adapter. */
uint32_t uni_a029_079230(uint32_t object);
/* 0x8C0B1804: semantic ordinary-RAM queue entry. Requires a mapped non-null
 * resolved actor; no guest frame, scratch-register, cycle or IRQ contract. */
uint32_t uni_a029_0b1804(uint32_t object);
/* 0x8C0C6200: semantic RAM helper below the 0824B8/0C6338 chain.
 * r0 is unspecified on a null context; this API returns zero in that case.
 * Non-null context and its actor must map to ordinary RAM. */
uint32_t uni_a029_0c6200(uint32_t selector, uint32_t context, uint32_t first, uint32_t second);
/* 0x8C0C6338: semantic RAM dispatcher with explicit guest stack-argument block.
 * arguments is original entry SP (context at +0), not host varargs. Dynamic
 * table targets remain explicit guest callbacks, not recovered callees. */
uint32_t uni_a029_0c6338(uint32_t selector, uint32_t arguments, const UniSec4Calls *calls);
/* 0x8C0824B8 | semantic RAM-domain resource drain. Requires
 * calls->resource_dispatch_scratch to point at the outgoing guest stack frame;
 * it invokes the recovered semantic dispatcher with the exact stack argument
 * block, not a register-argument substitute. */
uint32_t uni_a029_0824b8(const UniSec4Calls *calls);
/* 0x8C0BF2B8: semantic RAM helper below resource handler 0C3B34. Null actor
 * returns zero without touching outputs; non-null actor/word pointers are RAM.
 * Outputs may alias each other or actor fields, but not the private guest frame. */
uint32_t uni_a029_0bf2b8(uint32_t actor, uint32_t first, uint32_t second);
/* 0x8C0C3B34: EXPERIMENTAL semantic RAM prototype, rejected; the dispatcher
 * still selects the original handler. Arguments points to the guest word
 * cursor, not a host va_list. FPSCR PR=SZ=0; private frame disjoint from
 * actors/argument data. BF808/010978 leaks prior guest-frame bytes into
 * command RAM, so host locals alone are not equivalent.
 * The verified replacement is uni_a029_0c3b34_regs below. */
uint32_t uni_a029_0c3b34(uint32_t selector, uint32_t context, uint32_t arguments, const UniSec4Calls *calls);
typedef struct UniExtraFpuRegs {
    UniSec4Regs integer;
    uint32_t fr[16], xf[16]; /* Exact single-register bit patterns, including NaNs. */
    uint32_t fpscr, fpul;
} UniExtraFpuRegs;
typedef struct UniExtraFpuCalls {
    void *context;
    void (*poll)(void *context, uint32_t pc, UniExtraFpuRegs *regs);
    void (*invoke)(void *context, uint32_t target, UniExtraFpuRegs *regs);
} UniExtraFpuCalls;
/* Entry-only motion/frame/FPU bodies. 0840FA reuses uni_extra_multiply_parts_regs.
 * No runtime registration or independent SH-4/FPSCR acceptance implied. */
uint32_t uni_a029_0844fc_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
uint32_t uni_a029_084142_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* Full entry-only register transcription; all dispatcher callees remain explicit
 * live guest callbacks. Not independent semantic recovery or runtime acceptance. */
uint32_t uni_a029_0a2060_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* 0x8C0C3B34 | uni_a029_0c3b34_regs | verified */
/* Entry-only register/FPU/frame-preserving body. Callees require the full
 * live-context invoke callback; no semantic bridge fallback. Preserves the
 * private guest frame because 0BF808/010978 exposes it through command RAM.
 * Accepted only in the isolated full-frame differential: not registered in the
 * dispatcher, no internal resume table, no runtime/IRQ acceptance implied. */
uint32_t uni_a029_0c3b34_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* 0x8C0C6338 | uni_a029_0c6338_regs | lifted
 * Entry-only dispatcher transcription with its private guest frame and all four
 * emitted call sites explicit. The low-selector site routes 0x8C0C3B34 to the
 * verified register body; every other target stays an original guest callback.
 * Not registered in the dispatcher; no internal resume table. */
uint32_t uni_a029_0c6338_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* 0x8C0C4ACE / 0x8C0C4C32 | identical EC94 register pair | lifted
 * Entry-only register/FPU transcriptions with the private 32-byte frame, the
 * two saved dwords, the temporary argument pushes and the FPSCR.SZ pair store
 * of `fmov fr0,@r8`. The four callees stay explicit live-context callbacks;
 * the pair differs only in its constants 257/0x8C12CC6A vs 256/0x8C12CC6C.
 * Not registered in the dispatcher; no internal resume table. */
uint32_t uni_a029_0c4ace_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
uint32_t uni_a029_0c4c32_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* Remaining EC94 group A spawn bodies and the slot release. Entry-only
 * register/FPU transcriptions with their private frames, the temporary
 * argument pushes, the cursor alignment rule and the FPSCR.SZ pair store.
 * Every callee (0B16D4, 0825E4, 08D170, 0C62D6, 0BF2B8, 086F54) stays an
 * explicit live-context callback. Not registered in the dispatcher. */
uint32_t uni_a029_0c5588_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
uint32_t uni_a029_0c56f4_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
uint32_t uni_a029_0c5854_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
uint32_t uni_a029_0c5b42_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
uint32_t uni_a029_0c5c38_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* Alternating spawn pair 0x8C0C5238/0x8C0C53E0. Entry-only register/FPU
 * transcriptions with the private 32-byte frame, the two saved dwords, the
 * cursor alignment rule, the temporary argument pushes of 0B16D4 and the
 * FPSCR.SZ pair store. They differ only in the animation delta and the
 * variant constant 0x8C12CC74/0x8C12CC76. Every callee (0B16D4, 0BCA62,
 * 0939B0, 0825E4, 08D170, 0C62D6) stays an explicit live-context callback. */
uint32_t uni_a029_0c5238_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
uint32_t uni_a029_0c53e0_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* Double spawn 0x8C0C4F9C: two camera-centred effects, both tagged and driven
 * through the same callees; a null first allocation returns 0 and a null
 * second one releases the first through 0B1788. Frame 32 bytes plus r8/pr. */
uint32_t uni_a029_0c4f9c_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* Registered spawn 0x8C0C59E0: one camera-centred effect whose node (or null)
 * is published at 0x8C35BE08 + ((parent+220 &12)>>2)*36 and returned. Frame
 * 28 bytes plus r8/pr; three callees (0B16D4, 0825E4, 08D170). */
uint32_t uni_a029_0c59e0_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* Camera fan 0x8C0C4D9C: up to four effects in a counter loop whose two
 * back-edges keep the emitted interrupt poll, with a release chain through
 * 0B1788 on a failed allocation. Frame 48 bytes plus r8/pr; seven callees
 * (0B16D4, 0BCA62, 0939B0, 0825E4, 08D170, 0BF808, 0B1788). */
uint32_t uni_a029_0c4d9c_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* 0x8C0C6200 | uni_a029_0c6200_regs | lifted
 * Entry-only integer transcription with its private 20-byte frame. No callees
 * and no FPU state; the three emitted return paths are preserved. Not
 * registered in the dispatcher; no internal resume table or entry IRQ poll. */
uint32_t uni_a029_0c6200_regs(UniSec4Regs*, const UniExtraMemory*);
/* 0x8C0C62D6 | uni_a029_0c62d6_regs | lifted
 * Entry-only integer transcription with its private 12-byte frame. No callees
 * and no FPU state; the null-actor and full-table exits are preserved. Not
 * registered in the dispatcher; no internal resume table or entry IRQ poll. */
uint32_t uni_a029_0c62d6_regs(UniSec4Regs*, const UniExtraMemory*);
/* 0x8C0939B0 | uni_a029_0939b0_regs | lifted
 * Entry-only integer frame body; its one direct callee stays an explicit
 * live-context invoke_regs callback. Not registered in the dispatcher. */
uint32_t uni_a029_0939b0_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* 0x8C0BF808 | uni_a029_0bf808_regs | lifted
 * Entry-only integer frame body; the three selector branches and the tail call
 * keep their original live-context invoke_regs callbacks. Not registered. */
uint32_t uni_a029_0bf808_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* Register-exact companions of the four 0C3B34 callees that only had a
 * semantic RAM body: 0BF2B8, 0825E4, 0BCA62 and 0B1788. The entry poll and IRQ
 * delivery belong to the live adapters; 0B1788 keeps 079A54 explicit. */
uint32_t uni_a029_0bf2b8_regs(UniSec4Regs*, const UniExtraMemory*);
uint32_t uni_a029_0825e4_regs(UniSec4Regs*, const UniExtraMemory*);
uint32_t uni_a029_0bca62_regs(UniSec4Regs*, const UniExtraMemory*);
uint32_t uni_a029_0b1788_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* Entry-only register transcriptions. Guest callees stay explicit through
 * UniSec4Calls.invoke_regs, optionally composed with recovered bodies; not runtime
 * registration or natural-scenario acceptance. */
/* 0x8C082616 | uni_a029_082616_regs | lifted */
uint32_t uni_a029_082616_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* 0x8C082664 | uni_a029_082664_regs | lifted */
uint32_t uni_a029_082664_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* 0x8C0829AC | uni_a029_0829ac_regs | lifted
 * Entry-only frame-preserving body. The parser keeps its seven guest arguments;
 * all nested callees are explicit callbacks. No runtime/resume acceptance. */
uint32_t uni_a029_0829ac_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* 0x8C0991BE | entry-only caller; guest frame/context, not runtime registration. */
uint32_t uni_a029_context_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* Entry-only frame-preserving counterparts; not the semantic RAM-domain API. */
uint32_t uni_a029_0824b8_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
uint32_t uni_a029_0b1804_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* Global event queue only; original0A2060 dispatcher remains explicit. */
uint32_t uni_a029_08258c_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* 0x8C076808 | uni_a029_076808_regs | lifted
 * Entry-only register/frame counterpart of the resource/camera coordinator.
 * Six ordered callees (the first conditional on u32(actor+220)&0x300) stay
 * explicit live-context callbacks; the epilogue keeps the last callee's r0. */
uint32_t uni_a029_076808_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* 0x8C078F80 | uni_a029_078f80_regs | lifted
 * Entry-only register/frame counterpart of the selector/timer dispatcher.
 * The 13-entry braf switch keeps cell callee 0CF610, deferred reset 079130
 * and the defensive default tail jump as explicit original routes. */
uint32_t uni_a029_078f80_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
/* Exact register/stack body, including current runtime PR/SZ behavior.
 * Returns integer r0; the float result resides in FR0. Requires a full memory
 * bridge (tagged/plain/fast), not the ordinary-RAM null bridge. */
/* 0x8C095110 | uni_extra_u8_8_to_float | lifted */
uint32_t uni_extra_u8_8_to_float(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
/* Full FPU/register body. Explicit nested-call bridge
 * required; runtime acceptance and independent hardware equivalence pending. */
/* 0x8C084C86 | uni_extra_aux_operand_float_regs | lifted */
uint32_t uni_extra_aux_operand_float_regs(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);
uint32_t uni_extra_aux_reset_float1_regs(UniExtraFpuRegs*, const UniSec4Calls*, const UniExtraMemory*);
/* Later low-nibble extras: semantic APIs exclude stack/FPU register effects.
 * Register APIs preserve the integer Ctx contract through tagged memory. */
/* 0x8C083D80 | uni_extra_flag8_channel16 | lifted */
uint32_t uni_extra_flag8_channel16(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C083E0E | uni_extra_shift_right8_channel16 | lifted */
uint32_t uni_extra_shift_right8_channel16(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C083EA4 | uni_extra_flag16_pair16 | lifted */
uint32_t uni_extra_flag16_pair16(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C083F64 | uni_extra_flag16_triplet16 | lifted */
uint32_t uni_extra_flag16_triplet16(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C084C14 | uni_extra_aux_noop | lifted */
uint32_t uni_extra_aux_noop(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C084C2E | uni_extra_aux_reset_float1 | lifted */
uint32_t uni_extra_aux_reset_float1(uint32_t stream, uint32_t destination, uint32_t mode);
/* 0x8C084D02 | uni_extra_aux_pair_scaled4 | lifted */
uint32_t uni_extra_aux_pair_scaled4(uint32_t stream, uint32_t destination, uint32_t mode);
uint32_t uni_extra_flag8_channel16_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
uint32_t uni_extra_shift_right8_channel16_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
uint32_t uni_extra_flag16_pair16_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
uint32_t uni_extra_flag16_triplet16_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
uint32_t uni_extra_aux_noop_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
uint32_t uni_extra_aux_pair_scaled4_regs(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);
uint32_t uni_extra_multiply_parts_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                     const UniExtraMemory *memory);
uint32_t uni_extra_scaled_pair_relative_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                           const UniExtraMemory *memory);
uint32_t uni_extra_raw_channel16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                    const UniExtraMemory *memory);
uint32_t uni_extra_flag4_channel16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                      const UniExtraMemory *memory);
uint32_t uni_extra_scaled_channel256_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                        const UniExtraMemory *memory);
uint32_t uni_extra_scaled_pair16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                    const UniExtraMemory *memory);
uint32_t uni_extra_reset_channel_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                    const UniExtraMemory *memory);
/* Register/stack-preserving body, not yet a runtime override. */
uint32_t uni_extra_scaled_channel16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                       const UniExtraMemory *memory);
/* Register/stack/cycle-preserving bodies for the six dispatch targets the R03
 * extended trace observes but that the default runtime still runs as emitted
 * code. Entry-only transcriptions; they need the tagged memory bridge and, for
 * the `_fast` reads of type2_w2/type2_w4, read_fast. Not runtime overrides
 * until explicitly registered opt-in in recomp/devices/uni_manual.cpp. */
uint32_t uni_extra_noop_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory);
uint32_t uni_sec10_record_nop_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory);
uint32_t uni_sec10_record_type0_w0_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory);
uint32_t uni_sec10_record_type2_w0_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory);
uint32_t uni_sec10_record_type2_w2_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory);
uint32_t uni_sec10_record_type2_w4_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory);
uint32_t uni_descriptor_reset(uint32_t stream, uint32_t destination, uint32_t mode);
uint32_t uni_queue_extended_position(uint32_t context, uint32_t value, uint32_t x, uint32_t y);
uint32_t uni_queue_extended_value(uint32_t context, uint32_t value);
uint32_t uni_reset_collision_work(uint32_t object);
uint32_t uni_prepare_collision_work(uint32_t object);
uint32_t uni_resolve_body_record(uint32_t selector, uint32_t mode, uint32_t style);
int uni_animation_invoke_known(uint32_t target, uint32_t a, uint32_t b,
    uint32_t c, uint32_t d, uint32_t *result);
/* 0x8C0BCFEE | verified against SH-4: 13064 cases. */
uint32_t uni_read_external_combat_parameter(uint32_t selector, uint32_t record,
    uint32_t field);
/* Ordered shared stages of 8C06EDDC/8C06EAE4. */
uint32_t uni_action_refresh_byte(uint32_t actor);
uint32_t uni_action_retain_state_flags(uint32_t actor);
uint32_t uni_action_mark_changed(uint32_t actor);
uint32_t uni_action_clear_state_bit(uint32_t actor, uint32_t mask);
/* 0x8C076EAC: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c076eac(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C076EDE: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c076ede(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0773F8: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0773f8(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C07CBD8: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c07cbd8(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C09EB60: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c09eb60(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0A4A78: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0a4a78(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0CF610: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0cf610(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0DCAA8: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo del lote de movimiento transcrito (registros, ciclos exactos y destino del rts) */
uint32_t uni_8c0dcaa8(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0DCB04: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo del lote de movimiento transcrito (registros, ciclos exactos y destino del rts) */
uint32_t uni_8c0dcb04(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0BCA26: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0bca26(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C07FFD8: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c07ffd8(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080034: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080034(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080842: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080842(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080A6C: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080a6c(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080CD0: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080cd0(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080D10: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080d10(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080D84: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080d84(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080DD0: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080dd0(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0A36EA: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0a36ea(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C07914E: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c07914e(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C07A210: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c07a210(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C07A3E2: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c07a3e2(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C07A920: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c07a920(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C07DD9C: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c07dd9c(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C07F724: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c07f724(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080120: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080120(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C08026C: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c08026c(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0803D8: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0803d8(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080488: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080488(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080534: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080534(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0805E0: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0805e0(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080688: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080688(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080764: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080764(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C080828: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c080828(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0A3668: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0a3668(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0A3CAC: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0a3cac(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0A3A18: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0a3a18(UniSec4Regs *regs, const UniSec4Calls *calls);
/* 0x8C0BCF8C: transcribed from the generated unit by scripts/uni_transcode.py. cuerpo transcrito (registros, ciclos exactos y polls de IRQ con PC de sitio) */
uint32_t uni_8c0bcf8c(UniSec4Regs *regs, const UniSec4Calls *calls);
#endif
