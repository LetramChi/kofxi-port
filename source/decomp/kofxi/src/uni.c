/* UNI script addressing. Addresses/branch precedence checked against SH-4 pools. */
#include "uni.h"
#include "hal_mem.h"
#include <stdio.h>
#include <stdlib.h>

/* Shift-by-register helpers. Semantics copied from
 * third_party/dream-recomp/runtime/include/dream/runtime/sh4/ops.h: a non-negative count
 * shifts LEFT, a negative count shifts right by 32 - (count & 31), and the count is the low
 * five bits. The transcribed bodies call these rather than inlining a wrong shift. */
static uint32_t uni_shad(uint32_t value, uint32_t count)
{
    const uint32_t shift = count & 0x1Fu;
    if ((count & 0x80000000u) == 0u)
        return value << shift;
    if (shift == 0u)
        return (value & 0x80000000u) != 0u ? 0xFFFFFFFFu : 0u;
    return (uint32_t)((int32_t)value >> (32 - shift));
}

static uint32_t uni_shld(uint32_t value, uint32_t count)
{
    const uint32_t shift = count & 0x1Fu;
    if ((count & 0x80000000u) == 0u)
        return value << shift;
    if (shift == 0u)
        return 0u;
    return value >> (32 - shift);
}


/* Single-precision bit moves, as the SH-4 FMOV/FTC pairs do. */
static float uni_script_float_from_bits(uint32_t bits)
{
    float result;
    memcpy(&result, &bits, sizeof result);
    return result;
}

/* SH-4 FTRC.FPUL,FRm trunca hacia cero y satura: positivo fuera de rango
 * deja 0x7FFFFFFF; negativo fuera de rango o NaN deja 0x80000000. */
static int32_t uni_script_float_to_int_trunc(float value)
{
    if (value != value)
        return (int32_t)0x80000000u;
    if (value >= 2147483648.0f)
        return (int32_t)0x7FFFFFFFu;
    if (value <= -2147483648.0f)
        return (int32_t)0x80000000u;
    return (int32_t)value;
}

/* Coste real de las hojas cuyo precio depende del camino; el override lo
 * suma despues de llamar al handler C (patron A075). */
uint32_t uni_script_a03f_cycles;
uint32_t uni_script_a093_cycles;
uint32_t uni_script_a02f_cycles;
uint32_t uni_8c0d0514_cycles;
uint32_t uni_script_a031_cycles;
uint32_t uni_script_a03a_cycles;
uint32_t uni_interp_resolve_slot_cycles;
uint32_t uni_8c0a3806_cycles;


/* Native do/while longword fill: count is words, not bytes; zero wraps. */
void uni_8c022bc8(uint32_t destination, uint32_t value, uint32_t count)
{
    do {
        --count;
        hal_mem_write32(destination, value);
        destination += 4u;
    } while (count != 0u);
}
void uni_8c079850(void)
{
    for (uint32_t i = 0u; i < 256u; ++i) {
        hal_mem_write8(0x8C18FC66u + i * 52u, 0u);
        hal_mem_write32(0x8C193044u + i * 4u, 0x8C18FC44u + i * 52u);
    }
    for (uint32_t i = 0u; i < 256u; ++i) {
        hal_mem_write32(0x8C18F444u + i * 8u, 0u);
        hal_mem_write32(0x8C18F448u + i * 8u, 0u);
    }
    uni_8c022bc8(0x8C193448u, 0u, 0x20202u);
    hal_mem_write32(0x8C193448u, 0u);
    hal_mem_write32(0x8C19344Cu, 0x80808u);
    hal_mem_write32(0x8C213C50u, 0x8C193448u);
    hal_mem_write16(0x8C193444u, 0u);
}

void uni_8c079b32(uint32_t callback, uint32_t task)
{
    if (task != 0u) hal_mem_write32(task + 8u, callback);
}
void uni_8c079b50(uint32_t task)
{
    hal_mem_write32(task + 8u, hal_mem_read32(task + 12u));
}
void uni_8c095814(void)
{
    hal_mem_write8(0x8C27CA88u, hal_mem_read8(0x8C27CA88u) | 2u);
    hal_mem_write8(0x8C27CA88u, hal_mem_read8(0x8C27CA88u) & 254u);
    if ((hal_mem_read16(0x8C27CB64u) & 0xFF00u) == 0x0300u)
        hal_mem_write8(0x8C27CA89u, hal_mem_read8(0x8C27CA89u) | 3u);
}
void uni_8c095568(void)
{
    if (hal_mem_read8(0x8C27CB5Du) != 0u)
        hal_mem_write8(0x8C27CB5Eu, hal_mem_read8(0x8C27CB5Du));
    hal_mem_write8(0x8C27CB5Du, 0u);
    hal_mem_write8(0x8C27CB5Cu, 0u);
    hal_mem_write8(0x8C27CB61u, 0u);
    for (uint32_t side = 0u; side < hal_mem_read8(0x8C27CB70u); ++side)
        hal_mem_write8(0x8C27CBAEu + side * 504u, 0u);
}
void uni_8c095718(uint32_t side)
{
    hal_mem_write8(0x8C27CB6Cu + (side & 255u), 2u);
}
static uint32_t scene_signed_byte(uint32_t value)
{
    value &= 255u;
    return value < 128u ? value : value | 0xFFFFFF00u;
}
static void scene_side_modes(uint32_t mode)
{
    uint32_t side = 0u;
    while (scene_signed_byte(side) < scene_signed_byte(hal_mem_read8(0x8C27CB70u))) {
        uint32_t bit = 1u << (side & 31u);
        if ((hal_mem_read8(0x8C27CB5Eu) & bit) != 0u) {
            hal_mem_write8(0x8C27CA8Cu, hal_mem_read8(0x8C27CA8Cu) & ~bit);
            hal_mem_write8(0x8C27CA8Cu, hal_mem_read8(0x8C27CA8Cu) & ~(1u << ((side + 2u) & 31u)));
            if (mode == 2u) uni_8c095718(side); else uni_8c095732(side);
        }
        side = (side + 1u) & 255u;
    }
}
void uni_8c095600(void) { scene_side_modes(2u); }
void uni_8c095668(void) { scene_side_modes(3u); }
/* Only a private native stack write; no external semantic effect. */
void uni_8c0cec3c(uint32_t side) { (void)side; }
void uni_8c0cd9c4(uint32_t task)
{
    uni_8c095814();
    (void)uni_8c0a39c8();
    if (hal_mem_read16(0x8C27CB64u) == 0x0102u) {
        uni_8c079b50(task);
        uni_8c095568();
        return;
    }
    switch (uni_8c0cd84c() & 65535u) {
    case 0u: uni_8c079b32(0x8C0CA038u, task); break;
    case 1u: case 5u: uni_8c079b32(0x8C0D1D60u, task); break;
    case 2u: {
        uint32_t active = uni_8c0a3af0() & 255u;
        uni_8c0cec3c((active & 1u) != 0u ? 0u : 1u);
        uni_8c0cec4a((active & 1u) != 0u ? 1u : 0u);
        uni_8c079b32(0x8C0D1E14u, task);
        break;
    }
    case 3u:
        uni_8c079b32(0x8C0D3754u, task);
        uni_8c095568(); uni_8c095600(); break;
    case 4u:
        uni_8c079b32(0x8C0D73F8u, task);
        uni_8c095568(); uni_8c095668(); break;
    case 6u:
        uni_8c079b32(0x8C0E9B0Cu, task);
        hal_mem_write8(0x8C27CA9Cu, 13u); break;
    case 7u:
        uni_8c079b32(0x8C0EAD2Cu, task);
        uni_8c095568(); break;
    default: uni_8c079b32(0x8C0D1D60u, task); break;
    }
}

/* Side retirement dependencies: byte indices and ordered external accesses. */
void uni_8c0cee14(uint32_t side)
{
    side &= 255u;
    uint32_t index = uni_8c0eb008(hal_mem_read32(0x8C27CBE8u + side * 504u));
    if (index > 9u) return;
    hal_mem_write8(0x8C27D384u + side, hal_mem_read8(0x8C27D384u + side) | 1u);
    hal_mem_write8(0x8C36A464u + side, (uint8_t)index);
    hal_mem_write8(0x8C36A348u + side * 80u, 0u);
    hal_mem_write16(0x8C36A47Cu + side * 2u, 0u);
    hal_mem_write16(0x8C36A474u + side * 2u, 0u);
    hal_mem_write16(0x8C36A46Cu + side * 2u, 0u);
}
void uni_8c0ceec4(uint32_t side)
{
    side &= 255u;
    uint32_t index = uni_8c0eb054(hal_mem_read16(0x8C27CBB8u + side * 504u));
    if (index > 9u) return;
    hal_mem_write8(0x8C27D384u + side, hal_mem_read8(0x8C27D384u + side) | 2u);
    hal_mem_write8(0x8C36A468u + side, (uint8_t)index);
    hal_mem_write8(0x8C36A348u + side * 80u, 0u);
}
void uni_8c095732(uint32_t side)
{
    hal_mem_write8(0x8C27CB6Cu + (side & 255u), 3u);
}
void uni_8c0cec4a(uint32_t side)
{
    side &= 255u;
    hal_mem_write8(0x8C27CBAEu + side * 504u, 0u);
    uint32_t bit = 1u << (side & 31u);
    hal_mem_write8(0x8C27CB5Du, hal_mem_read8(0x8C27CB5Du) & ~bit);
    hal_mem_write8(0x8C27CB5Eu, hal_mem_read8(0x8C27CB5Eu) | bit);
    uni_8c0cee14(side);
    uni_8c0ceec4(side);
    hal_mem_write16(0x8C27CA92u, 0u);
    hal_mem_write16(0x8C27CA94u, 59u);
    uni_8c095732(side);
    hal_mem_write8(0x8C27CA8Cu, hal_mem_read8(0x8C27CA8Cu) | (1u << ((side + 2u) & 31u)));
}

/* 0x8C0A39C8: exact-value=2 mask across four side records. */
uint32_t uni_8c0a39c8(void)
{
    uint32_t mask = 0u;
    for (uint32_t side = 0u; side < 4u; ++side)
        if (hal_mem_read8(0x8C27CBAEu + side * 0x1F8u) == 2u)
            mask |= 1u << side;
    return mask;
}

/* 0x8C0A3AF0: reread byte bound each iteration; SHAD wraps shift low5.
 * The accumulating/return byte is signed on load, even beyond normal sides. */
uint32_t uni_8c0a3af0(void)
{
    uint32_t mask = 0u;
    for (uint32_t side = 0u; side < hal_mem_read8(0x8C27CB70u); ++side) {
        uint32_t bit = hal_mem_read8(0x8C27CBAAu + side * 0x1F8u) & 1u;
        mask = (mask | (bit << (side & 31u))) & 255u;
    }
    return mask < 128u ? mask : mask | 0xFFFFFF00u;
}
/* 0x8C0A3B50: query order is significant; zero low2 activity returns2,
 * matching exact-value2 and activity low2 returns1, otherwise0. */
uint32_t uni_8c0a3b50(void)
{
    uint32_t selected = uni_8c0a39c8() & 3u;
    uint32_t active = uni_8c0a3af0() & 3u;
    if (active == 0u) return 2u;
    return (selected & active) != 0u ? 1u : 0u;
}

/* First unsigned threshold <= argument; preserve source table order. */
uint32_t uni_8c0eb008(uint32_t value)
{
    for (uint32_t i = 0u; i < 10u; ++i)
        if (hal_mem_read32(0x8C18914Cu + i * 16u) <= value) return i;
    return 10u;
}
uint32_t uni_8c0eb054(uint32_t value)
{
    value &= 0xFFFFu;
    if (value >= 0x8000u) value |= 0xFFFF0000u;
    for (uint32_t i = 0u; i < 10u; ++i) {
        uint32_t threshold = hal_mem_read16(0x8C1891EAu + i * 12u);
        if (threshold >= 0x8000u) threshold |= 0xFFFF0000u;
        if (threshold <= value) return i;
    }
    return 10u;
}
void uni_8c0cecec(void)
{
    hal_mem_write16(0x8C27CA8Au, hal_mem_read16(0x8C27CA8Au) & 0xFFFEu);
    for (uint32_t side = 0u; side < 4u; ++side) {
        if ((hal_mem_read8(0x8C27CB5Du) & (1u << side)) == 0u) continue;
        uint32_t index = uni_8c0eb008(hal_mem_read32(0x8C27CBE8u + side * 504u));
        if (index > 9u) continue;
        hal_mem_write16(0x8C27CA8Au, hal_mem_read16(0x8C27CA8Au) | 1u);
        hal_mem_write8(0x8C36A464u + side, (uint8_t)index);
        hal_mem_write8(0x8C369DE4u, (uint8_t)(index + 1u));
    }
}
void uni_8c0ced80(void)
{
    hal_mem_write16(0x8C27CA8Au, hal_mem_read16(0x8C27CA8Au) & 0xFFFDu);
    for (uint32_t side = 0u; side < 4u; ++side) {
        if ((hal_mem_read8(0x8C27CB5Du) & (1u << side)) == 0u) continue;
        uint32_t index = uni_8c0eb054(hal_mem_read16(0x8C27CBB8u + side * 504u));
        if (index > 9u) continue;
        hal_mem_write16(0x8C27CA8Au, hal_mem_read16(0x8C27CA8Au) | 2u);
        hal_mem_write8(0x8C36A468u + side, (uint8_t)index);
        hal_mem_write8(0x8C369DE5u, (uint8_t)(index + 1u));
    }
}

/* Traza opcional del selector de escena: dice de donde sale el valor (la
 * mascara de actividad, los bits de lado o el rango) que decide la transicion.
 * Con K' el valor 3 (fin de combate) aparece sin que haya un KO. */
void (*kofxi_scene_selector_trace)(uint32_t selected, uint32_t activity,
    uint32_t combined, uint32_t side_bits, uint32_t range) = 0;

/* 0x8C0CD84C scene continuation selector, preserving discarded mask reads. */
uint32_t uni_8c0cd84c(void)
{
    if (hal_mem_read16(0x8C27CB64u) == 0x102u) return 1u;
    uint32_t selected = uni_8c0a39c8() & 3u;
    for (uint32_t side = 0u; side < 4u; ++side)
        if ((hal_mem_read8(0x8C27CB5Du) & (1u << side)) != 0u) break;
    if (selected != 0u) {
        uint32_t combined = uni_8c0a3b50() & 255u;
        (void)hal_mem_read32(0x8C35BF24u);
        if (combined == 0u) {
            const uint32_t result = hal_mem_read8(0x8C27CA9Cu) == 7u ? 6u : 1u;
            if (kofxi_scene_selector_trace)
                kofxi_scene_selector_trace(result, 0u, combined, 0u,
                    hal_mem_read8(0x8C27CB70u));
            return result;
        }
        if (combined == 1u || combined == 2u) {
            if (kofxi_scene_selector_trace)
                kofxi_scene_selector_trace(1u, 0u, combined, 0u,
                    hal_mem_read8(0x8C27CB70u));
            return 1u;
        }
    }
    const uint32_t activity = uni_8c0a3af0() & 255u;
    if (activity != 0u) {
        if (kofxi_scene_selector_trace)
            kofxi_scene_selector_trace(2u, activity, 0u, 0u,
                hal_mem_read8(0x8C27CB70u));
        return 2u;
    }
    uni_8c0cecec();
    uni_8c0ced80();
    const uint32_t side = hal_mem_read16(0x8C27CA8Au) & 3u;
    const uint32_t result = side != 0u ? 7u : 4u;
    if (kofxi_scene_selector_trace)
        kofxi_scene_selector_trace(result, activity, 0u, side,
            hal_mem_read8(0x8C27CB70u));
    return result;
}

/* 0x8C0950CC scene word transition; does not decide winner/progression. */
void uni_8c0950cc(uint32_t next_scene)
{
    uint16_t previous = hal_mem_read16(0x8C27CB64u);
    hal_mem_write16(0x8C27CB66u, previous);
    hal_mem_write16(0x8C27CB64u, (uint16_t)next_scene);
    hal_mem_write8(0x8C27CAA4u, 0u);
}
#include <string.h>

/* 0x8C08D170. Single precision (FPSCR PR=SZ=0). This is stateful:
 * the old byte counter offsets the table value; it wraps after 255.
 * No bounds checks are present in the original selector/table arithmetic. */
uint32_t uni_creation_offset_row(uint32_t descriptor, uint32_t type)
{
    if (type == 9u || type == 10u) return 0u;
    return hal_mem_read8(0x8C217F2Cu + ((descriptor & 12u) >> 2u) * 3u
        + ((descriptor & 48u) >> 4u));
}
uint32_t uni_creation_counter_take(uint32_t address)
{
    uint32_t old = hal_mem_read8(address);
    hal_mem_write8(address, (uint8_t)(old + 1u));
    return old;
}
float uni_creation_offset_factor(void)
{
    uint32_t bits = hal_mem_read32(0x8C08D268u);
    float result; memcpy(&result, &bits, sizeof result); return result;
}
float uni_creation_offset_base(uint32_t row, uint32_t type)
{
    uint32_t bits = hal_mem_read32(0x8C12AAE4u + row * 44u + type * 4u);
    float result; memcpy(&result, &bits, sizeof result); return result;
}
float uni_creation_offset_scale(uint32_t old, float factor)
{
    volatile float result = (float)old * factor;
    return result;
}
float uni_creation_offset_combine(uint32_t lane, float base, float offset)
{
    volatile float result = lane ? base - offset : base + offset;
    return result;
}
float uni_8c08d170(uint32_t descriptor, uint32_t selector)
{
    uint32_t type = selector & 0x7Fu;
    uint32_t lane = (selector >> 7u) & 1u;
    uint32_t row = uni_creation_offset_row(descriptor, type);
    uint32_t old = uni_creation_counter_take(0x8C217F45u + row * 22u + type * 2u + lane);
    float factor = uni_creation_offset_factor();
    float offset = uni_creation_offset_scale(old, factor);
    float base = uni_creation_offset_base(row, type);
    return uni_creation_offset_combine(lane, base, offset);
}

/* 0x8C0A5A50. The guest also stores the low word in its private stack, but
 * returns the original 32-bit load in r0. Do not narrow the return value or
 * clamp side/index: neither operation occurs in the native helper. */
uint32_t uni_team_resource_raw(uint32_t side, uint32_t resource_index)
{
    return hal_mem_read32(0x8C27CBDCu + side * 0x1F8u + resource_index * 4u);
}

/* 0x8C0B6388, including leaf resolver 0x8C0BCA26. Preserve the variant
 * fallback, word action truncation and signed byte return. The original
 * imposes no bounds on the action byte lookup after the offset table. */
uint32_t uni_action_classification(uint32_t selector, uint32_t variant, uint32_t action)
{
    uint32_t row = hal_mem_read8(0x8C35B058u + (selector & 0xFFFFu));
    uint32_t base = hal_mem_read32(0x8C35B1FCu + row * 0x98u);
    uint32_t raw = 0u;
    if (base != 0u) {
        uint32_t offset = hal_mem_read16(base + (variant & 0xFFu) * 2u);
        if (offset == 0xFFFFu) offset = hal_mem_read16(base);
        base += offset;
        base += hal_mem_read16(base);
        raw = hal_mem_read8(base + 80u + (action & 0xFFFFu));
    }
    raw = hal_mem_read8(0x8C111630u + (raw >> 4u));
    return raw < 0x80u ? raw : raw | 0xFFFFFF00u;
}

/* Instruction cycles of 0x8C0B6388 including its fixed 16-byte table copy
 * and leaf resolver. Excludes interrupts and device/event work. */
uint32_t uni_action_classification_cycles(uint32_t selector, uint32_t variant)
{
    uint32_t row = hal_mem_read8(0x8C35B058u + (selector & 0xFFFFu));
    uint32_t base = hal_mem_read32(0x8C35B1FCu + row * 0x98u);
    if (base == 0u) return 145u;
    return hal_mem_read16(base + (variant & 0xFFu) * 2u) == 0xFFFFu ? 181u : 178u;
}

/* 0x8C07EE94. Both classifiers are called before selecting the branch. */
uint32_t uni_action_cancel_classification(uint32_t selector, uint32_t variant,
    uint32_t current_action, uint32_t target_action, uint32_t flags)
{
    uint32_t current = uni_action_classification(selector, variant, current_action) & 0xF0u;
    uint32_t target = uni_action_classification(selector, variant, target_action) & 0xF0u;
    if (current == 0x40u) {
        if (target == 0x40u) return (flags & 0x00800010u) != 0u ? 4u : 0u;
        if (target == 0x50u || target == 0x60u) return 1u;
    } else if (current == 0x50u || current == 0x60u) {
        if (target == 0x50u) return 1u;
        if (target == 0x60u) return 2u;
    }
    return 0u;
}

/* 0x8C07E94C. Availability is narrowed to a signed word by the guest,
 * although the underlying resource reader returns the full uint32. */
uint32_t uni_command_resources_available(uint32_t actor, uint32_t candidate)
{
    uint32_t side = (hal_mem_read32(actor + 0xDCu) & 12u) >> 2u;
    uint32_t first_word = uni_team_resource_raw(side, 0u) & 0xFFFFu;
    uint32_t second_word = uni_team_resource_raw(side, 1u) & 0xFFFFu;
    int32_t first = first_word < 0x8000u ? (int32_t)first_word : (int32_t)first_word - 65536;
    int32_t second = second_word < 0x8000u ? (int32_t)second_word : (int32_t)second_word - 65536;
    uint32_t first_flags = hal_mem_read8(candidate + 34u);
    uint32_t second_flags = hal_mem_read8(candidate + 35u);
    uint32_t first_cost = 112u * ((first_flags >> 2u) & 7u) + 28u * (first_flags & 3u);
    uint32_t second_cost = 112u * ((second_flags >> 2u) & 7u) + 28u * (second_flags & 3u);
    if (hal_mem_read8(candidate + 42u) <= 1u) {
        uint32_t transition = uni_action_cancel_classification(
            hal_mem_read16(actor + 0xEAu), hal_mem_read8(actor + 0xF7u),
            hal_mem_read16(actor + 0xECu), hal_mem_read16(candidate),
            hal_mem_read32(actor + 0xF8u));
        if ((transition & 3u) != 0u) second_cost += 112u;
    }
    return first >= (int32_t)first_cost && second >= (int32_t)second_cost ? 1u : 0u;
}

/* Guest RAM loads outside SDRAM are unmapped in the SH-4 harness. Do not let
 * HAL's release alias mask turn an invalid pointer into an unrelated RAM read. */
static int uni_sdram_range(uint32_t address, uint32_t length)
{
    const uint32_t physical = address & 0x1FFFFFFFu;
    return length != 0u && physical >= 0x0C000000u
        && physical <= 0x0D000000u - length;
}

static uint32_t uni_sdram_read32_or_zero(uint32_t address)
{
    return uni_sdram_range(address, 4u) ? hal_mem_read32(address) : 0u;
}

/* 0x8C0BC8E8. Class remap -> descriptor stride -> script section.
 * Flags have ordered precedence: Sec4, then Sec6, then Sec8.
 * The no-mask path returns the sign-extended remap byte, NOT NULL.
 * No bounds or NULL guards are present in the original.
 */
uint32_t uni_select_script_section(uint32_t selector, uint32_t flags)
{
    uint8_t row = hal_mem_read8(0x8C35B058u + (selector & 0xFFFFu));
    uint32_t field;
    if ((flags & 0x00008300u) != 0u) {
        field = 0x8C35B200u;
    } else if ((flags & 0x00600C00u) != 0u) {
        field = 0x8C35B208u;
    } else if ((flags & 0x01803000u) != 0u) {
        field = 0x8C35B210u;
    } else {
        /* Explicit sign extension avoids implementation-defined uint8_t -> int8_t. */
        return row < 0x80u ? (uint32_t)row : (uint32_t)row | 0xFFFFFF00u;
    }
    return hal_mem_read32(field + (uint32_t)row * 0x98u);
}

/* 0x8C096016. The table's u16 offsets are relative to its payload start,
 * after count + offset table, not relative to the section start.
 * SH-4 reads count before the chosen offset; additions wrap at 32 bits.
 */
uint32_t uni_resolve_script_entry(uint32_t selector, uint32_t flags, uint32_t entry)
{
    uint32_t section = uni_select_script_section(selector, flags);
    uint32_t table = section + 2u;
    uint32_t count = hal_mem_read16(section);
    uint32_t offset = hal_mem_read16(table + entry * 2u);
    return table + count * 2u + offset;
}

/* 0x8C0825E4. Request is deferred: writes ID at state+0xC and sets bit 8
 * at state+8. It does not decode the record or copy hitboxes itself.
 */
uint32_t uni_request_animation(uint32_t animation, uint32_t state)
{
    hal_mem_write16(state + 0x0Cu, (uint16_t)animation);
    uint32_t flags = hal_mem_read32(state + 8u);
    hal_mem_write32(state + 8u, flags | 8u);
    return 0u;
}

/* 0x8C097E38. A000 consumes one word and writes it directly to the pending
 * action field. It does not apply A001's animation gate or A01B's sentinel.
 */
uint32_t uni_script_a000(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    hal_mem_write16(object + 0xF2u, hal_mem_read16(operands));
    return 1u;
}

/* 0x8C097E5A. A001's operand is read only if object+0x438 bit 1 is set.
 * Original mov.w sign-extends the animation, then the callee retains u16.
 * Returns one operand word consumed even when the gate is closed.
 */
uint32_t uni_script_a001(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    if ((hal_mem_read8(object + 0x438u) & 2u) != 0u) {
        uint32_t animation = hal_mem_read16(operands);
        (void)uni_request_animation(animation, object + 0x268u);
    }
    return 1u;
}

/* 0x8C09879C | uni_script_a010 | verified
 * If object+0x438 bit 1 is set, sets bit 6 in that same byte. The original reads
 * the byte once for the gate and again for the read-modify-write; preserve both.
 */
uint32_t uni_script_a010(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)operands; (void)context;
    if ((hal_mem_read8(object + 0x438u) & 2u) != 0u)
        hal_mem_write8(object + 0x438u, (uint8_t)(hal_mem_read8(object + 0x438u) | 0x40u));
    return 0u;
}

/* 0x8C098912. Clears bit 9 in object+0x498. The SH-4 leaf saves all three
 * arguments, performs one 32-bit read/modify/write, and returns zero.
 */
uint32_t uni_script_a015(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)operands; (void)context;
    hal_mem_write32(object + 0x498u, hal_mem_read32(object + 0x498u) & 0xFFFFFDFFu);
    return 0u;
}

/* 0x8C0989DE. The first operand is the value to commit and the second is an
 * index. The handler decrements a nonzero index once, checks bit 7 of the
 * current animation record at object+0x268+14, and commits when the resulting
 * index is <= record byte +19. The 0xFFFF value instead sets bit 2 of
 * object+0x438. The animation-record gate is read even when the index is zero.
 */
uint32_t uni_script_a01a(uint32_t operands, uint32_t object, uint32_t context)
{
    const uint32_t record = object + 0x268u;
    const uint16_t value = hal_mem_read16(operands);
    uint16_t index = hal_mem_read16(operands + 2u);
    (void)context;
    if (index != 0u) --index;
    if ((hal_mem_read16(record + 14u) & 0x80u) != 0u &&
        index <= hal_mem_read8(record + 19u)) {
        if (value == 0xFFFFu) {
            hal_mem_write8(object + 0x438u,
                (uint8_t)(hal_mem_read8(object + 0x438u) | 4u));
        } else {
            hal_mem_write16(object + 0x242u, value);
        }
    }
    return 2u;
}

/* 0x8C097D08. Store the supplied halfword in object+0xF2, except for the
 * 0xFFFF sentinel, which sets bit 2 of object+0x438. */
uint32_t uni_8c097d08(uint32_t object, uint32_t value)
{
    value &= 0xFFFFu;
    if (value == 0xFFFFu) {
        hal_mem_write8(object + 0x438u,
            (uint8_t)(hal_mem_read8(object + 0x438u) | 4u));
    } else {
        hal_mem_write16(object + 0xF2u, (uint16_t)value);
    }
    return 1u;
}

static uint32_t uni_sec4_original_call(const UniSec4Calls *calls, uint32_t target,
    unsigned argument_count, uint32_t r4, uint32_t r5, uint32_t r6);

/* 0x8C099846. Escribe el segundo operando en la tabla de halfwords que
 * empieza en object+0x406, indexada por el primero: consume dos operandos. */
uint32_t uni_script_a034(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint32_t index = hal_mem_read16(operands);
    hal_mem_write16(object + 0x406u + index * 2u, hal_mem_read16(operands + 2u));
    return 2u;
}

/* 0x8C099886. Como la A034, pero suma el segundo operando a la entrada de la
 * tabla en vez de escribirla. */
uint32_t uni_script_a035(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint32_t index = hal_mem_read16(operands);
    const uint16_t value = hal_mem_read16(operands + 2u);
    const uint32_t address = object + 0x406u + index * 2u;
    hal_mem_write16(address,
        (uint16_t)(hal_mem_read16(address) + value));
    return 2u;
}

/* Coste del camino de la A075, medido contra los bloques generados del guest:
 * 65+2*mode sin disparo y 88+2*mode con disparo para los modos 0..5; 96 para el
 * modo 6 (siempre dispara) y 73 para cualquier otro (no dispara).  Lo usa el
 * override para cobrar los mismos ciclos que el bloque traducido. */
uint32_t uni_script_a075_cycles = 0u;

/* 0x8C09C6B8. Toma tres operandos: un valor, una referencia y un modo.  Compara
 * el reloj de ronda (u16 en 0x8C27CB78) con la referencia segun el modo (0..6;
 * cualquier otro no dispara) y, si la comparacion se cumple, pasa el valor por
 * 0x8C097D08 (lo guarda en object+0xF2, salvo 0xFFFF, que marca el bit 2 de
 * object+0x438).  Devuelve 3. */
uint32_t uni_script_a075(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint16_t value = hal_mem_read16(operands);
    const uint16_t reference = hal_mem_read16(operands + 2u);
    const uint16_t mode = hal_mem_read16(operands + 4u);
    /* El original carga el reloj con mov.w (signo-extendido), pero la
     * referencia y el modo con extu.w: la comparacion es de 32 bits con el
     * reloj como int16 y la referencia como 0..65535. */
    const int32_t clock = (int16_t)hal_mem_read16(0x8C27CB78u);
    const int32_t reference_value = (int32_t)reference;
    uint32_t take;
    switch (mode) {
    case 0u: take = clock == reference_value; break;
    case 1u: take = clock != reference_value; break;
    case 2u: take = clock > reference_value; break;
    case 3u: take = clock < reference_value; break;
    case 4u: take = clock >= reference_value; break;
    case 5u: take = clock <= reference_value; break;
    case 6u: take = 1u; break;
    default: take = 0u; break;
    }
    if (mode <= 5u)
        uni_script_a075_cycles = 65u + 2u * mode + (take ? 23u : 0u);
    else if (mode == 6u)
        uni_script_a075_cycles = 96u;
    else
        uni_script_a075_cycles = 73u;
    if (take) (void)uni_8c097d08(object, value);
    return 3u;
}

/* 0x8C0987CC. Escribe el operando en u16[object+0x42E] y luego fuerza el
 * nibble alto a 0xF (escribe, relee y hace OR con 0xF000). Devuelve 1. */
uint32_t uni_script_a011(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint16_t value = hal_mem_read16(operands);
    hal_mem_write16(object + 0x42Eu, value);
    hal_mem_write16(object + 0x42Eu,
        (uint16_t)(hal_mem_read16(object + 0x42Eu) | 0xF000u));
    return 1u;
}

/* 0x8C09811A. Toma un operando y escribe su byte bajo en la tabla de cuatro
 * bytes 0x8C369E9C, en el indice que dan los bits 2..3 de u32[object+0xDC].
 * Pasa por el helper 0x8C0DB530, que solo hace el almacenamiento. Devuelve 1. */
uint32_t uni_script_a009(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint16_t value = hal_mem_read16(operands);
    const uint32_t slot = (hal_mem_read32(object + 0xDCu) & 12u) >> 2;
    hal_mem_write8(0x8C369E9Cu + slot, (uint8_t)value);
    return 1u;
}

/* 0x8C099A48. Escribe el segundo operando en la tabla de halfwords que empieza
 * en resolved+0x406, indexada por el primero.  El destino sale del forwarder
 * 0x8C096792(object), recuperado en C por uni_interp_resolve_slot.  Devuelve 2. */
uint32_t uni_script_a03a(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls)
{
    (void)context;
    (void)calls;
    const uint32_t index = hal_mem_read16(operands);
    const uint16_t value = hal_mem_read16(operands + 2u);
    const uint32_t target = uni_interp_resolve_slot(object);
    /* Base del handler (34) mas el forwarder, que deja su coste exacto. */
    uni_script_a03a_cycles = 34u + uni_interp_resolve_slot_cycles;
    hal_mem_write16(target + 0x406u + index * 2u, value);
    return 2u;
}

/* 0x8C098D44. Familia A01E/A021: op0 y op1 en dos mitades; el tercero pasa
 * por float[object+0x94] y FTRC, y se guarda su mitad baja. Luego enciende
 * el bit 0 de u16[object+0x46C]. Devuelve 3. */
uint32_t uni_script_a022(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint16_t first = hal_mem_read16(operands);
    hal_mem_write16(object + 0x43Cu, first);
    const uint16_t second = hal_mem_read16(operands + 2u);
    hal_mem_write16(object + 0x43Eu, second);
    const uint16_t third = hal_mem_read16(operands + 4u);
    const float scale = uni_script_float_from_bits(hal_mem_read32(object + 0x94u));
    const volatile float product = (float)(int32_t)third * scale;
    const uint32_t converted = (uint32_t)uni_script_float_to_int_trunc(product);
    hal_mem_write16(object + 0x440u, (uint16_t)(converted & 0xFFFFu));
    hal_mem_write16(object + 0x46Cu,
        (uint16_t)(hal_mem_read16(object + 0x46Cu) | 0x0001u));
    return 3u;
}

/* 0x8C09C8F8. Enciende el bit 8 de u32[object+0x410] y escribe el operando
 * en u16[object+0x424]. Devuelve 1. */
uint32_t uni_script_a078(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    hal_mem_write32(object + 0x410u,
        hal_mem_read32(object + 0x410u) | 0x00000100u);
    const uint16_t value = hal_mem_read16(operands);
    hal_mem_write16(object + 0x424u, value);
    return 1u;
}

/* 0x8C0D04B0. Fila de la tabla de contextos indexada por lado, grupo y el
 * byte bajo del selector. */
uint32_t uni_8c0d04b0(uint32_t descriptor, uint32_t selector)
{
    /* El indice puede pasar de 0xFF (grupo 1 + byte 0xFF), asi que no se
     * puede reutilizar uni_8c0d0c60, que enmascara el selector a 8 bits. */
    const uint32_t side = (descriptor & 0xCu) >> 2u;
    const uint32_t index = ((descriptor & 0x30u) >> 4u) * 2u
        + (selector & 0xFFu);
    return hal_mem_read32(0x8C27CC3Cu + side * 0x1F8u + index * 4u);
}

/* 0x8C0D0514. Resuelve la fila y devuelve su campo +0x10 (o 0). Deja en
 * uni_8c0d0514_cycles el coste del camino, para el override de A02F. */
uint32_t uni_8c0d0514(uint32_t descriptor, uint32_t selector)
{
    const uint32_t row = uni_8c0d04b0(descriptor, selector);
    if (row == 0u) {
        uni_8c0d0514_cycles = 60u;
        return 0u;
    }
    const uint32_t context = hal_mem_read32(row + 0x10u);
    uni_8c0d0514_cycles = context == 0u ? 59u : 58u;
    return context;
}

/* 0x8C0995EE. Si byte[object+0x438] tiene el bit 2, lee dos operandos y
 * escribe el segundo en u16[0x8C0D0514(u32[object+0xDC], op0)+0xF2]; si no,
 * devuelve 2 sin tocarlos. Devuelve 2. */
uint32_t uni_script_a02f(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    if ((hal_mem_read8(object + 0x438u) & 2u) == 0u) {
        uni_script_a02f_cycles = 17u;
        return 2u;
    }
    const uint16_t first = hal_mem_read16(operands);
    const uint16_t second = hal_mem_read16(operands + 2u);
    const uint32_t target = uni_8c0d0514(hal_mem_read32(object + 0xDCu), first);
    uni_script_a02f_cycles = 41u + uni_8c0d0514_cycles;
    hal_mem_write16(target + 0xF2u, second);
    return 2u;
}

/* 0x8C098B8A. Escribe dos mitades y la mitad baja de
 * float(operando2) * float[object+0x94]; luego levanta el bit 3 de
 * u16[object+0x46C]. Devuelve 3. */
uint32_t uni_script_a01e(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint16_t first = hal_mem_read16(operands);
    hal_mem_write16(object + 0x44Eu, first);
    const uint16_t second = hal_mem_read16(operands + 2u);
    hal_mem_write16(object + 0x450u, second);
    const uint16_t third = hal_mem_read16(operands + 4u);
    const float scale = uni_script_float_from_bits(hal_mem_read32(object + 0x94u));
    const volatile float product = (float)(int32_t)third * scale;
    const uint32_t converted = (uint32_t)uni_script_float_to_int_trunc(product);
    hal_mem_write16(object + 0x452u, (uint16_t)(converted & 0xFFFFu));
    hal_mem_write16(object + 0x46Cu,
        (uint16_t)(hal_mem_read16(object + 0x46Cu) | 0x0008u));
    return 3u;
}

/* 0x8C098CD6. Igual que A01E pero en object+0x460/+0x462/+0x464 y con el
 * bit 6 (0x40) de u16[object+0x46C]. Devuelve 3. */
uint32_t uni_script_a021(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint16_t first = hal_mem_read16(operands);
    hal_mem_write16(object + 0x460u, first);
    const uint16_t second = hal_mem_read16(operands + 2u);
    hal_mem_write16(object + 0x462u, second);
    const uint16_t third = hal_mem_read16(operands + 4u);
    const float scale = uni_script_float_from_bits(hal_mem_read32(object + 0x94u));
    const volatile float product = (float)(int32_t)third * scale;
    const uint32_t converted = (uint32_t)uni_script_float_to_int_trunc(product);
    hal_mem_write16(object + 0x464u, (uint16_t)(converted & 0xFFFFu));
    hal_mem_write16(object + 0x46Cu,
        (uint16_t)(hal_mem_read16(object + 0x46Cu) | 0x0040u));
    return 3u;
}

/* 0x8C099E34. Si byte[object+0x438] tiene la mascara 0x02 (bit 1),
 * llama al helper 0x8C0A4B3C: alterna 0x02 de byte[object+0x8C] y
 * limpia 0x01 (bit 0) de u32[object+0x48C]. Devuelve 0. */
uint32_t uni_script_a03f(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)operands;
    (void)context;
    const uint8_t flags = hal_mem_read8(object + 0x438u);
    if ((flags & 2u) != 0u) {
        const uint8_t bit = hal_mem_read8(object + 0x8Cu);
        hal_mem_write8(object + 0x8Cu, (uint8_t)(bit ^ 2u));
        const uint32_t word = hal_mem_read32(object + 0x48Cu);
        hal_mem_write32(object + 0x48Cu, word & 0xFFFFFFFEu);
        uni_script_a03f_cycles = 39u;
    } else {
        uni_script_a03f_cycles = 12u;
    }
    return 0u;
}

/* 0x8C09D8E8. Resuelve el contexto con 0x8C0A3806(u32[object+0xDC]) y
 * enciende en u16[resuelto+0x488] los bits del operando. Devuelve 1. */
uint32_t uni_script_a093(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint32_t descriptor = hal_mem_read32(object + 0xDCu);
    const uint32_t parent = uni_descriptor_fighter_context(descriptor);
    const uint32_t target = parent == 0u ? 0u : hal_mem_read32(parent + 0x10u);
    uni_script_a093_cycles = 26u + (parent == 0u ? 38u : 40u);
    const uint16_t mask = hal_mem_read16(operands);
    hal_mem_write16(target + 0x488u,
        (uint16_t)(hal_mem_read16(target + 0x488u) | mask));
    return 1u;
}

/* 0x8C09B860. Levanta el bit 19 de u32[object+0x270]. Sin operandos. */
uint32_t uni_script_a060(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)operands;
    (void)context;
    hal_mem_write32(object + 0x270u,
        hal_mem_read32(object + 0x270u) | 0x00080000u);
    return 0u;
}

/* 0x8C09B892. Apaga el bit 19 de u32[object+0x270]. Sin operandos. */
uint32_t uni_script_a061(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)operands;
    (void)context;
    hal_mem_write32(object + 0x270u,
        hal_mem_read32(object + 0x270u) & 0xFFF7FFFFu);
    return 0u;
}

/* 0x8C09A92C. Apaga en el byte object+0x39F los bits del operando. */
uint32_t uni_script_a04d(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    const uint16_t mask = hal_mem_read16(operands);
    hal_mem_write8(object + 0x39Fu,
        (uint8_t)(hal_mem_read8(object + 0x39Fu) & (uint8_t)~mask));
    return 1u;
}

/* 0x8C09A126. Levanta el bit 2 de object+0x438 y no consume operandos. Es la
 * misma marca que ponen la A01A y 0x8C097D08 para el centinela 0xFFFF. */
uint32_t uni_script_a042(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)operands;
    (void)context;
    hal_mem_write8(object + 0x438u,
        (uint8_t)(hal_mem_read8(object + 0x438u) | 4u));
    return 0u;
}

/* 0x8C099684. Escribe el operando (un byte) en object+0xF7 y levanta el bit
 * 6 de object+0x498.  Si el actor cae en el dominio que el forwarder
 * 0x8C096792 reconoce (bit 0x01E03C00 de object+0xDC), el destino no es el
 * actor sino el objeto que ese forwarder devuelve.  Consume un operando.
 *
 * El forwarder se resuelve en C con uni_interp_resolve_slot; el verificador
 * cubre sus dos ramas (tabla 0x8C0D0C60 y contexto 0x8C0A3806) y los modos
 * observados. La aceptacion runtime sigue pendiente. */
uint32_t uni_script_a031(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls)
{
    (void)context;
    (void)calls;
    uint32_t target = object;
    const uint32_t mode = hal_mem_read32(object + 0xDCu);
    if ((mode & 0x01E03C00u) != 0u) {
        target = uni_interp_resolve_slot(object);
        /* Base con llamada (38) mas el forwarder. */
        uni_script_a031_cycles = 38u + uni_interp_resolve_slot_cycles;
    } else {
        /* Rama sin forwarder: solo la escritura y el flag. */
        uni_script_a031_cycles = 32u;
    }
    hal_mem_write8(target + 0xF7u, hal_mem_read8(operands));
    hal_mem_write32(target + 0x498u, hal_mem_read32(target + 0x498u) | 64u);
    return 1u;
}

/* 0x8C0980CE. Como A006, pero con el bit 3 de los flags de object+0x410 y el
 * operando en object+0x41A. */
uint32_t uni_script_a007(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    hal_mem_write32(object + 0x410u, hal_mem_read32(object + 0x410u) | 8u);
    hal_mem_write16(object + 0x41Au, hal_mem_read16(operands));
    return 1u;
}

/* 0x8C098160. Como A006 y A007: bit 0x10 de los flags de object+0x410 y el
 * operando en object+0x41C. */
uint32_t uni_script_a00a(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    hal_mem_write32(object + 0x410u, hal_mem_read32(object + 0x410u) | 0x10u);
    hal_mem_write16(object + 0x41Cu, hal_mem_read16(operands));
    return 1u;
}

/* 0x8C098510. Pone a cero la palabra de object+0x400. */
uint32_t uni_script_a00d(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)operands; (void)context;
    hal_mem_write16(object + 0x400u, 0u);
    return 0u;
}

/* 0x8C098094. Encola una accion: pone el bit 2 de object+0x410 y guarda el
 * operando u16 en object+0x418.  El orden importa: los flags se tocan antes
 * de leer el operando.  Consume un operando. */
uint32_t uni_script_a006(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    hal_mem_write32(object + 0x410u, hal_mem_read32(object + 0x410u) | 4u);
    hal_mem_write16(object + 0x418u, hal_mem_read16(operands));
    return 1u;
}

/* 0x8C098A54. Apply the operand pair only when its mask overlaps the
 * object's gate byte at +0x281. */
uint32_t uni_script_a01b(uint32_t operands, uint32_t object, uint32_t context)
{
    uint16_t value = hal_mem_read16(operands);
    uint16_t mask = hal_mem_read16(operands + 2u);
    uint8_t gate = hal_mem_read8(object + 0x281u);
    (void)context;
    if ((mask & gate) != 0u) (void)uni_8c097d08(object, value);
    return 2u;
}

/* SH-4 FTRC: truncate toward zero, saturate, and map NaN to INT32_MIN. */
static uint32_t uni_ftrc(float value)
{
    if (value != value) return 0x80000000u;
    if (value >= 2147483648.0f) return 0x7FFFFFFFu;
    if (value <= -2147483648.0f) return 0x80000000u;
    return (uint32_t)(int32_t)value;
}

/* 0x8C0997CC. Escribe la coordenada Y del actor: escala el segundo operando
 * por el float de actor+0x94, lo trunca con FTRC y le suma una base global
 * (0x8C21799A si el primer operando no es cero, 0x8C27CA82 si lo es).  Limpia
 * actor+0x4C y consume dos operandos. */
uint32_t uni_script_a033(uint32_t operands, uint32_t object, uint32_t context)
{
    uint16_t flag = hal_mem_read16(operands);
    uint16_t value = hal_mem_read16(operands + 2u);
    uint32_t factor_bits = hal_mem_read32(object + 0x94u);
    float factor;
    float product;
    uint16_t base;
    (void)context;
    memcpy(&factor, &factor_bits, sizeof(factor));
    product = (float)value * factor;
    base = hal_mem_read16(flag == 0u ? 0x8C27CA82u : 0x8C21799Au);
    hal_mem_write16(object + 2u, (uint16_t)(base + (uint16_t)uni_ftrc(product)));
    hal_mem_write32(object + 0x4Cu, 0u);
    return 2u;
}

/* 0x8C098AAE. Store two words and a scaled, truncated third operand, then
 * arm object+0x46C bit 1. The multiply and FTRC are single-precision SH-4
 * operations; only the low halfword of FPUL is written. */
uint32_t uni_script_a01c(uint32_t operands, uint32_t object, uint32_t context)
{
    uint16_t first = hal_mem_read16(operands);
    /* Traza opcional: dice que registro de dano deja puesto la accion y
     * donde vive (object + 0x442).  Es el mapa real accion -> registro, que no
     * es la tabla de la Sec17 que usa el visor.
     * Ver docs/research/runtime/action-record-map-2026-10-22.md. */
    if (getenv("KOFXI_C_TRACE_A01C") != NULL)
        fprintf(stderr, "kofxi a01c: record=%u object=0x%08X\n",
                (unsigned)first, (unsigned)object);
    uint16_t second;
    uint16_t scale;
    uint32_t factor_bits;
    float factor;
    float product;
    uint16_t flags;
    (void)context;
    hal_mem_write16(object + 0x442u, first);
    second = hal_mem_read16(operands + 2u);
    hal_mem_write16(object + 0x444u, second);
    scale = hal_mem_read16(operands + 4u);
    factor_bits = hal_mem_read32(object + 0x94u);
    memcpy(&factor, &factor_bits, sizeof(factor));
    product = (float)scale * factor;
    hal_mem_write16(object + 0x446u, (uint16_t)uni_ftrc(product));
    flags = hal_mem_read16(object + 0x46Cu);
    hal_mem_write16(object + 0x46Cu, (uint16_t)(flags | 2u));
    return 3u;
}

/* 0x8C098E20. Unsigned operand threshold against object+0x400. */
uint32_t uni_script_a024(uint32_t operands, uint32_t object, uint32_t context)
{
    uint16_t value = hal_mem_read16(operands);
    uint16_t threshold = hal_mem_read16(operands + 2u);
    uint16_t current;
    (void)context;
    current = hal_mem_read16(object + 0x400u);
    if (threshold <= current) (void)uni_8c097d08(object, value);
    return 2u;
}

/* 0x8C099450. The second operand is shifted into the high halfword and then
 * compared as a signed 32-bit value against object+0x1C. */
uint32_t uni_script_a02c(uint32_t operands, uint32_t object, uint32_t context)
{
    uint16_t value = hal_mem_read16(operands);
    uint16_t threshold = hal_mem_read16(operands + 2u);
    uint32_t shifted = (uint32_t)threshold << 16;
    uint32_t current = hal_mem_read32(object + 0x1Cu);
    (void)context;
    if ((current ^ 0x80000000u) <= (shifted ^ 0x80000000u))
        (void)uni_8c097d08(object, value);
    return 2u;
}

/* 0x8C09BE06. Select a side-specific gate using object+0xDC, and commit the
 * operand through the shared sentinel/value helper when bit 0 is set. */
uint32_t uni_script_a06a(uint32_t operands, uint32_t object, uint32_t context)
{
    uint16_t value = hal_mem_read16(operands);
    uint32_t side = (hal_mem_read32(object + 0xDCu) & 0xCu) >> 2;
    uint16_t gate = hal_mem_read16(0x8C27CBB6u + side * 0x1F8u);
    (void)context;
    if ((gate & 1u) != 0u)
        (void)uni_8c097d08(object, value);
    return 1u;
}

/* 0x8C09BE64. Arm the side-specific gate word used by A06A. */
uint32_t uni_script_a06b(uint32_t operands, uint32_t object, uint32_t context)
{
    uint32_t side = (hal_mem_read32(object + 0xDCu) & 0xCu) >> 2;
    uint32_t gate = 0x8C27CBB6u + side * 0x1F8u;
    uint16_t flags = hal_mem_read16(gate);
    (void)operands;
    (void)context;
    hal_mem_write16(gate, (uint16_t)(flags | 2u));
    return 0u;
}

/* 0x8C09CC98. Resolve the fighter context and conditionally commit the first
 * operand when its mode bit is set and its selector matches the second. */
uint32_t uni_script_a080(uint32_t operands, uint32_t object, uint32_t context)
{
    uint16_t value = hal_mem_read16(operands);
    uint16_t selector = hal_mem_read16(operands + 2u);
    uint32_t resolved = uni_interp_resolve_slot(object);
    uint32_t mode = hal_mem_read32(resolved + 0x498u);
    (void)context;
    if ((mode & 0x20u) != 0u && hal_mem_read16(resolved + 0xECu) == selector)
        (void)uni_8c097d08(object, value);
    return 2u;
}

static uint32_t uni_sec4_original_call(const UniSec4Calls *calls, uint32_t target,
    unsigned argument_count, uint32_t r4, uint32_t r5, uint32_t r6)
{
    return calls->invoke(calls->context, target, argument_count, r4, r5, r6);
}

void uni_request_copy20(uint32_t destination, uint32_t source)
{
    uint32_t pending = hal_mem_read32(source + 16u);
    for (uint32_t offset = 16u; offset != 0u; offset -= 4u) {
        uint32_t next = hal_mem_read32(source + offset - 4u);
        hal_mem_write32(destination + offset, pending);
        pending = next;
    }
    hal_mem_write32(destination, pending);
}
/* Fixed-size path of 0FC7E0. Preserve access widths and overlap direction. */
static void uni_request_copy14(uint32_t destination, uint32_t source)
{
    if (destination == source)
        return;
    uint32_t width = ((destination | source) & 1u) == 0u ? 2u : 1u;
    if (destination < source) {
        for (uint32_t offset = 0u; offset < 14u; offset += width) {
            if (width == 2u) {
                uint16_t value = hal_mem_read16(source + offset);
                hal_mem_write16(destination + offset, value);
            } else {
                uint8_t value = hal_mem_read8(source + offset);
                hal_mem_write8(destination + offset, value);
            }
        }
    } else {
        for (uint32_t offset = 14u; offset != 0u;) {
            offset -= width;
            if (width == 2u) {
                uint16_t value = hal_mem_read16(source + offset);
                hal_mem_write16(destination + offset, value);
            } else {
                uint8_t value = hal_mem_read8(source + offset);
                hal_mem_write8(destination + offset, value);
            }
        }
    }
}

/* Stage 1 of 0x8C055784: full-queue check, index bump and opcode byte. Returns 0 and
 * writes `*destination` when the record fits, or 0x0A000001 when the queue is full.
 * The 14-byte payload copy stays outside on purpose: a caller that delegates it to the
 * original 0x8C0FC7E0 must perform it exactly once, because two copies over overlapping
 * buffers are not idempotent (the verified domain includes deltas -16..32). */
uint32_t uni_8c055784_begin(uint32_t entry, uint32_t *destination, uint32_t *system_out,
    uint32_t *pending_out)
{
    uint32_t system = hal_mem_read32(0x8C13E044u);
    *system_out = system;
    uint32_t compare = hal_mem_read32(system + 12u);
    *pending_out = compare;
    if ((int32_t)compare >= 32) {
        *destination = 0u;
        return 0x0A000001u;
    }
    /* The original re-reads the count for the index after the compare: both reads are part
     * of the ordered access trace, so this stage keeps them separate. */
    uint32_t index = hal_mem_read32(system + 12u);
    hal_mem_write32(system + 12u, index + 1u);
    uint32_t base = hal_mem_read32(system + 8u);
    uint32_t opcode = hal_mem_read32(entry + 8u);
    *destination = base + index * 16u;
    hal_mem_write8(*destination, (uint8_t)opcode);
    return 0u;
}

/* Stage 2 of 0x8C055784: clear the entry and drop one pending request. Returns the count
 * value it wrote, which is what the original leaves in r2 after the transfer. */
uint32_t uni_8c055784_finish(uint32_t entry, uint32_t *system_out, uint32_t *count_out)
{
    /* Order matters: the original clears the entry before re-reading the system pointer,
     * and the differential compares ordered accesses, not just their count. */
    hal_mem_write32(entry, 0u);
    uint32_t system = hal_mem_read32(0x8C13E044u);
    uint32_t next = hal_mem_read32(system + 24u) - 1u;
    hal_mem_write32(system + 24u, next);
    *system_out = system;
    *count_out = next;
    return next;
}

uint32_t uni_8c055784(uint32_t entry, const UniSec4Calls *calls)
{
    uint32_t destination = 0u, system = 0u, pending = 0u;
    uint32_t status = uni_8c055784_begin(entry, &destination, &system, &pending);
    if (status == 0u) {
        uint32_t finish_system = 0u, finish_count = 0u;
        uni_request_copy14(destination + 2u, entry + 12u);
        (void)uni_8c055784_finish(entry, &finish_system, &finish_count);
    } else {
        (void)uni_sec4_original_call(calls, 0x8C0336A8u, 2u,
            0x8C055784u, status, 0u);
    }
    return status;
}

/* Stages of 0x8C0556F0. The original runs this inside a critical section (SR mask raised to
 * 15 and restored) and polls for interrupts on every loop back-edge, neither of which the
 * body can express: the adapter owns the SR mask, the loop and the polls. */
void uni_8c0556f0_begin(const UniSec4Calls *calls)
{
    uint32_t system = hal_mem_read32(0x8C13E044u);
    hal_mem_write32(system + 44u, hal_mem_read32(system + 44u) + 1u);
    system = hal_mem_read32(0x8C13E044u);
    (void)uni_sec4_original_call(calls, 0x8C058D0Cu, 2u,
        hal_mem_read32(system + 152u), 1u, 0u);
}

/* One loop test: reads the system pointer and the count, exactly as the original does. */
uint32_t uni_8c0556f0_count(void)
{
    uint32_t system = hal_mem_read32(0x8C13E044u);
    return hal_mem_read32(system + 12u);
}

/* Address of the record whose opcode byte the loop clears. */
uint32_t uni_8c0556f0_record(uint32_t index)
{
    uint32_t system = hal_mem_read32(0x8C13E044u);
    return hal_mem_read32(system + 8u) + index * 16u;
}

void uni_8c0556f0_finish(void)
{
    uint32_t system = hal_mem_read32(0x8C13E044u);
    hal_mem_write32(system + 12u, 0u);
    system = hal_mem_read32(0x8C13E044u);
    hal_mem_write32(system + 36u, 0u);
}

void uni_8c0556f0(const UniSec4Calls *calls)
{
    uni_8c0556f0_begin(calls);
    /* Signed comparison, as the original: count 0xFFFFFFFF/0x80000000 must exit at once
     * instead of clearing a huge region. */
    for (uint32_t index = 0u;; ++index) {
        uint32_t count = uni_8c0556f0_count();
        if ((int32_t)index >= (int32_t)count)
            break;
        hal_mem_write8(uni_8c0556f0_record(index), 0u);
    }
    uni_8c0556f0_finish();
}

/* Stages of 0x8C05567C. The original interleaves three reads of the system pointer with the
 * field reads before the five-argument transfer call, and pushes the queue argument on the
 * stack: the stages keep that order, the adapter owns the stack, cycles and registers. */
uint32_t uni_8c05567c_begin(const UniSec4Calls *calls, uint32_t *queued, uint32_t *parity_cycles)
{
    uint32_t system = hal_mem_read32(0x8C13E044u);
    uint32_t count = hal_mem_read32(system + 12u);
    if (count == 0u) {
        /* Nothing queued: the original jumps straight to the epilogue without the second
         * call. `queued` keeps that distinguishable from a successful first call. */
        *queued = 0u;
        *parity_cycles = 0u;
        return 0u;
    }
    *queued = 1u;
    count = hal_mem_read32(system + 12u);
    if ((count & 1u) != 0u) {
        count = hal_mem_read32(system + 12u);
        hal_mem_write32(system + 12u, count + 1u);
        *parity_cycles = 6u;  /* bt charge plus the odd block */
    } else {
        *parity_cycles = 4u;  /* bt charge plus the taken branch */
    }
    uint32_t queue = hal_mem_read32(0x8C13E044u) + 8u;
    uint32_t count_ptr = hal_mem_read32(0x8C13E044u);
    uint32_t buffer_ptr = hal_mem_read32(0x8C13E044u);
    uint32_t entries = hal_mem_read32(count_ptr + 12u);
    uint32_t resource_ptr = hal_mem_read32(0x8C13E044u);
    uint32_t buffer = hal_mem_read32(buffer_ptr + 8u);
    uint32_t resource = hal_mem_read32(resource_ptr + 48u);
    uint32_t arguments[5] = {resource, buffer, entries * 16u, 0x8C0556F0u, queue};
    return calls->invoke_many(calls->context, 0x8C01BB58u, 5u, arguments);
}

/* Success path only: the second original call and the +40 bump. *branch_cycles reports the
 * charges around that call so an adapter can account them (4 on failure, 7 on success). */
uint32_t uni_8c05567c_finish(const UniSec4Calls *calls, uint32_t *branch_cycles)
{
    uint32_t parameter_system = hal_mem_read32(0x8C13E044u);
    uint32_t resource_system = hal_mem_read32(0x8C13E044u);
    uint32_t parameter = hal_mem_read32(parameter_system + 160u);
    uint32_t resource = hal_mem_read32(resource_system + 48u);
    uint32_t status = uni_sec4_original_call(calls, 0x8C0320DCu, 2u, resource, parameter, 0u);
    if (status != 0u) {
        *branch_cycles = 4u;
        return status;
    }
    uint32_t system = hal_mem_read32(0x8C13E044u);
    hal_mem_write32(system + 40u, hal_mem_read32(system + 40u) + 1u);
    *branch_cycles = 7u;
    return 0u;
}

uint32_t uni_8c05567c(const UniSec4Calls *calls)
{
    uint32_t queued = 0u, parity = 0u, branch = 0u;
    uint32_t status = uni_8c05567c_begin(calls, &queued, &parity);
    if (queued != 0u && status == 0u)
        status = uni_8c05567c_finish(calls, &branch);
    if (status != 0u)
        return uni_sec4_original_call(calls, 0x8C0336A8u, 2u, 0x8C05567Cu, status, 0u);
    return 0u;
}

/* 0x8C075A2C: state driver of the actor update; see uni.h. Calls written through
 * uni_sec4_original_call keep the original callees' effects and cycles, and the local copies of
 * frame slots keep the external access order identical to the generated unit. */
/* 0x8C0A42C8: see uni.h. The frame slots of the generated unit are private, so the body keeps the
 * index in a local and the external access order is the same: the descriptor word first, then the
 * table word. */
/* 0x8C0A4410: see uni.h. The three table bases and their counts come from the literals of the
 * generated unit; the loop keeps the index in a local (the original keeps it in its private frame)
 * and the external order is the same: flag word, then per iteration the index byte, the table
 * entry and the call. */
/* 0x8C075952: see uni.h. No external access of its own: only the frame push/pop, which are
 * private, and the call through the bridge. */
/* The three index helpers below keep the generated frame slots in locals; their only external
 * access is the final table read, so the ordered-access comparison sees exactly that. */
uint32_t uni_8c0a377a(uint32_t descriptor)
{
    const uint32_t bank = (descriptor & 12u) >> 2;
    const uint32_t slot = (descriptor & 48u) >> 4;
    return hal_mem_read32(0x8C27CC0Cu + bank * 504u + slot * 4u);
}

uint32_t uni_8c0a4a38(uint32_t descriptor)
{
    const uint32_t bank = (descriptor & 12u) >> 2;
    const uint32_t slot = (descriptor & 48u) >> 4;
    return (uint32_t)(int32_t)(int8_t)hal_mem_read8(0x8C27CCA0u + bank * 504u + slot * 32u + 1u);
}

uint32_t uni_8c0bca62(uint32_t selector)
{
    const uint32_t index = (uint32_t)(uint16_t)selector;
    const uint32_t byte = (uint32_t)(int32_t)(int8_t)hal_mem_read8(0x8C35B058u + index);
    return (uint32_t)((byte & 0xFFu) * 152u) + 0x8C35B1D8u;
}

uint32_t uni_8c075952(uint32_t actor, const UniSec4Calls *calls)
{
    return uni_sec4_original_call(calls, 0x8C0DC6B4u, 1u, actor, 0u, 0u);
}

uint32_t uni_8c0a4410(uint32_t actor, const UniSec4Calls *calls)
{
    uint32_t table;
    uint32_t count;
    if ((hal_mem_read32(actor + 1172u) & 1u) != 0u) {
        table = 0x8C12B450u;
        count = 6u;
    } else if ((hal_mem_read32(actor + 1164u) & 0x00020000u) != 0u) {
        table = 0x8C12B430u;
        count = 8u;
    } else {
        table = 0x8C12B3DCu;
        count = 21u;
    }
    uint32_t index = 0u;
    while (index < count) {
        hal_mem_write8(0x8C3599C0u, (uint8_t)index);
        const uint32_t target = hal_mem_read32(table + index * 4u);
        const uint32_t status = uni_sec4_original_call(calls, target, 1u, actor, 0u, 0u);
        /* -1 is the "keep going" sentinel: the original branches to the increment when the
         * sign-extended 16-bit status equals -1, and only returns for anything else, through a
         * sign-extending word load. */
        if ((int16_t)status != (int16_t)-1)
            return (uint32_t)(int32_t)(int16_t)status;
        index += 1u;
    }
    return 0xFFFFFFFFu;
}

uint32_t uni_8c0a42c8(uint32_t descriptor)
{
    /* The original reloads r4's value from its private frame and masks it; it never dereferences
     * the argument, so the only external access is the table word. */
    const uint32_t index = (descriptor & 12u) >> 2;
    return (uint32_t)(int32_t)(int16_t)hal_mem_read16(0x8C27CBB6u + index * 504u);
}

uint32_t uni_8c075a2c(uint32_t actor, const UniSec4Calls *calls)
{
    const uint32_t descriptor = hal_mem_read32(actor + 16u);
    const uint32_t index = (hal_mem_read32(descriptor + 220u) & 12u) >> 2;
    const uint32_t record = uni_sec4_original_call(calls, 0x8C0A377Au, 1u,
        hal_mem_read32(descriptor + 220u), 0u, 0u);
    uint32_t context = hal_mem_read32(record + 16u);
    if ((hal_mem_read32(context + 1176u) & 0x08000000u) != 0u &&
        (int16_t)hal_mem_read16(context + 236u) == 0) {
        /* Both failing branches of the guard at 0x8C075A62/0x8C075A6C jump straight to
         * 0x8C075AE8, so the flag clear, the +0xF0 copy and the first state update only run on
         * this path. */
        hal_mem_write32(context + 228u, hal_mem_read32(context + 224u));
        hal_mem_write16(context + 234u, (uint16_t)(uni_sec4_original_call(calls, 0x8C0A4A38u, 1u,
            hal_mem_read32(context + 228u), 0u, 0u) & 0xFFu));
        hal_mem_write32(context + 156u, uni_sec4_original_call(calls, 0x8C0BCA62u, 1u,
            (uint32_t)(int32_t)(int16_t)hal_mem_read16(context + 234u), 0u, 0u));
        hal_mem_write32(context + 1176u, hal_mem_read32(context + 1176u) & 0xF7FFFFFFu);
        hal_mem_write16(context + 240u, (uint16_t)(int16_t)hal_mem_read16(context + 232u));
        (void)uni_sec4_original_call(calls, 0x8C06E3A8u, 1u, context, 0u, 0u);
    }
    (void)uni_sec4_original_call(calls, 0x8C076870u, 1u, context, 0u, 0u);
    hal_mem_write16(0x8C27CD94u + index * 504u, hal_mem_read16(context));
    const uint32_t selected = uni_sec4_original_call(calls, 0x8C0A4410u, 1u, context, 0u, 0u);
    if ((int16_t)selected != -1) {
        const uint32_t flags = uni_sec4_original_call(calls, 0x8C0A42C8u, 1u,
            hal_mem_read32(context + 220u), 0u, 0u);
        if ((flags & 0x2020u) != 0u) {
            hal_mem_write16(context + 244u, (uint16_t)(int16_t)selected);
        } else {
            hal_mem_write16(context + 240u, (uint16_t)(int16_t)selected);
            (void)uni_sec4_original_call(calls, 0x8C06E3A8u, 1u, context, 0u, 0u);
        }
    }
    return uni_sec4_original_call(calls, 0x8C075952u, 1u, context, 0u, 0u);
}

uint32_t uni_8c04b3d4(uint32_t scratch, const UniSec4Calls *calls)
{
    uint32_t status = 0u;
    uint32_t system = hal_mem_read32(0x8C13E044u);
    if (system == 0u) {
        status = 0x0D000001u;
        goto finish;
    }
    uint32_t queue = system + 8u;
    uint32_t capacity = hal_mem_read32(queue + 12u);
    uint32_t initial_count = hal_mem_read32(queue + 16u);
    if (capacity == 0u)
        goto finish;
    (void)uni_sec4_original_call(calls, 0x8C04BE14u, 2u,
        hal_mem_read32(system + 152u), scratch, 0u);
    if (hal_mem_read8(scratch) != 0u) {
        status = 0x0B000003u;
        goto finish;
    }
    if (hal_mem_read32(queue + 28u) == 1u) {
        status = 0x0B000003u;
        goto finish;
    }
    hal_mem_write32(queue + 28u, 1u);
    if ((int32_t)capacity > 0) {
        uint32_t transferred = 0u;
        uint32_t scanned = 0u;
        do {
            uint32_t cursor = hal_mem_read32(queue + 24u);
            hal_mem_write32(queue + 24u, cursor + 1u);
            uint32_t base = hal_mem_read32(queue + 8u);
            if (hal_mem_read32(queue + 24u) == capacity)
                hal_mem_write32(queue + 24u, 0u);
            uint32_t entry = base + cursor * 32u;
            if (hal_mem_read32(entry) == 1u) {
                status = uni_8c055784(entry, calls);
                if (status != 0u)
                    goto finish;
                ++transferred;
                if (transferred == 32u || transferred == initial_count)
                    break;
            }
            ++scanned;
        } while ((int32_t)scanned < (int32_t)capacity);
    }
    status = uni_8c05567c(calls);
finish:
    if (status != 0u)
        (void)uni_sec4_original_call(calls, 0x8C0336A8u, 2u,
            0x8C04B3D4u, status, 0u);
    return status;
}

uint32_t uni_8c031eb0(uint32_t request, const UniSec4Calls *calls)
{
    uint32_t status = 0u;
    uint32_t system = hal_mem_read32(0x8C13E044u);
    if (system == 0u) {
        status = 0x0D000001u;
    } else {
        uint32_t queue = system + 8u;
        uint32_t count = hal_mem_read32(queue + 16u);
        uint32_t capacity = hal_mem_read32(queue + 12u);
        if (count == 256u) {
            status = 0x0A000001u;
        } else {
            uint32_t cursor = hal_mem_read32(queue + 20u);
            hal_mem_write32(queue + 20u, cursor + 1u);
            uint32_t base = hal_mem_read32(queue + 8u);
            if (hal_mem_read32(queue + 20u) == capacity)
                hal_mem_write32(queue + 20u, 0u);
            uint32_t entry = base + cursor * 32u;
            hal_mem_write32(entry, 1u);
            uni_request_copy20(entry + 8u, request);
            uint32_t ticks = uni_sec4_original_call(calls, 0x8C021DFEu, 0u, 0u, 0u, 0u);
            hal_mem_write32(entry + 4u, ticks);
            hal_mem_write32(queue + 16u, hal_mem_read32(queue + 16u) + 1u);
        }
    }
    if (status != 0u)
        (void)uni_sec4_original_call(calls, 0x8C0336A8u, 2u, 0x8C031EB0u, status, 0u);
    return status;
}

uint32_t uni_8c01cfa8(uint32_t resource, const UniSec4Calls *calls)
{
    uint32_t status;
    if (hal_mem_read32(0x8C13E044u) == 0u) {
        status = 0x0D000001u;
    } else if (resource == 0u) {
        status = 0x07000103u;
    } else {
        hal_mem_write32(0x8C1329E8u, 18u);
        hal_mem_write8(0x8C1329ECu, hal_mem_read8(resource));
        uint32_t mode = hal_mem_read32(resource + 104u);
        hal_mem_write8(0x8C1329EDu, mode == 1u ? 0u : 1u);
        status = uni_8c031eb0(0x8C1329E8u, calls);
    }
    if (status != 0u)
        (void)uni_sec4_original_call(calls, 0x8C0336A8u, 2u, 0x8C01CFA8u, status, 0u);
    return status;
}

void uni_8c0a082e(uint32_t kind, uint32_t index, const UniSec4Calls *calls)
{
    index &= 255u;
    if ((kind & 255u) != 0u) {
        uint32_t resource_record = hal_mem_read32(0x8C27D580u + index * 4u);
        uint32_t resource = hal_mem_read32(resource_record);
        (void)uni_sec4_original_call(calls, 0x8C0A0648u, 1u, resource, 0u, 0u);
        uint32_t record = hal_mem_read32(0x8C27D598u + index * 4u);
        if (hal_mem_read32(record) != 0u) {
            record = hal_mem_read32(0x8C27D598u + index * 4u);
            uint32_t task = hal_mem_read32(record);
            uint32_t data = hal_mem_read32(task + 16u);
            hal_mem_write8(data + 9u, 1u);
        }
        record = hal_mem_read32(0x8C27D598u + index * 4u);
        hal_mem_write32(record, 0u);
        record = hal_mem_read32(0x8C27D598u + index * 4u);
        hal_mem_write8(record + 4u, 0u);
    } else {
        uint32_t resource = hal_mem_read32(0x8C27D3F0u + index * 4u);
        (void)uni_8c01cfa8(resource, calls);
        uint32_t address = 0x8C27D480u + index * 8u;
        if (hal_mem_read32(address) != 0u) {
            uint32_t task = hal_mem_read32(address);
            uint32_t data = hal_mem_read32(task + 16u);
            hal_mem_write8(data + 9u, 1u);
        }
        hal_mem_write32(address, 0u);
        hal_mem_write8(0x8C27D484u + index * 8u, 0u);
    }
}

void uni_8c0a0906(const UniSec4Calls *calls)
{
    for (uint32_t i = 0u; i < 6u; ++i) {
        uint32_t record = hal_mem_read32(0x8C27D598u + i * 4u);
        if (hal_mem_read32(record) == 0u) continue;
        uni_8c0a082e(1u, i, calls);
        record = hal_mem_read32(0x8C27D598u + i * 4u);
        hal_mem_write32(record, 0u);
        record = hal_mem_read32(0x8C27D598u + i * 4u);
        hal_mem_write8(record + 4u, 0u);
    }
    for (uint32_t i = 0u; i < 32u; ++i) {
        if (hal_mem_read32(0x8C27D480u + i * 8u) == 0u) continue;
        uni_8c0a082e(0u, i, calls);
        hal_mem_write32(0x8C27D480u + i * 8u, 0u);
        hal_mem_write8(0x8C27D484u + i * 8u, 0u);
    }
}

/* 0x8C022BE0: do/while byte fill, including count0 wrap. Callers here
 * guard zero size before invoking it; do not give it standard memset semantics. */
uint32_t uni_task_byte_read(uint32_t address) { return hal_mem_read8(address); }
void uni_task_byte_write(uint32_t address, uint32_t value) { hal_mem_write8(address, (uint8_t)value); }
void uni_8c022be0(uint32_t destination, uint32_t value, uint32_t count)
{
    do {
        --count;
        uni_task_byte_write(destination++, (uint8_t)value);
    } while (count != 0u);
}
/* 0x8C0FC9F4 bounded name copy. The nonzero source byte is read twice. */
uint32_t uni_8c0fc9f4(uint32_t destination, uint32_t source, uint32_t count)
{
    uint32_t written = 0u, cursor = destination;
    while (written < count) {
        if (uni_task_byte_read(source) == 0u) break;
        uint8_t value = uni_task_byte_read(source++);
        ++written;
        uni_task_byte_write(cursor++, value);
    }
    while (written < count) {
        ++written;
        uni_task_byte_write(cursor++, 0u);
    }
    return destination;
}

/* 0x8C079CD8 heap allocation. Arithmetic is modulo32, comparisons use
 * the signedness of the original instructions. No invented list guards. */
uint32_t uni_heap_word_read(uint32_t address) { return hal_mem_read32(address); }
void uni_heap_word_write(uint32_t address, uint32_t value) { hal_mem_write32(address, value); }
uint32_t uni_8c079cd8(uint32_t size)
{
    uint32_t adjusted = size + 3u;
    if ((adjusted & 0x80000000u) != 0u) adjusted += 3u;
    uint32_t words = (adjusted >> 2u) | ((adjusted & 0x80000000u) ? 0xC0000000u : 0u);
    if (words == 0u) return 0u;
    uint32_t needed = words * 4u + 8u;
    uint32_t previous = uni_heap_word_read(0x8C213C50u);
    uint32_t node = previous;
    for (;;) {
        uint32_t available = uni_heap_word_read(node + 4u);
        if ((needed ^ 0x80000000u) <= (available ^ 0x80000000u)) {
            if (uni_heap_word_read(node + 4u) == needed) {
                uni_heap_word_write(node + 4u, 0u - needed);
                /* These diagnostic loads affect only a private counter, but
                 * remain external reads in the original access contract. */
                (void)uni_heap_word_read(node);
                (void)uni_heap_word_read(node);
                return node + 8u;
            }
            if (needed + 8u <= uni_heap_word_read(node + 4u)) {
                uint32_t remainder = node + needed;
                uint32_t next = uni_heap_word_read(node);
                if (next != 0u) next = uni_heap_word_read(node);
                uni_heap_word_write(remainder, next);
                if (node != previous) uni_heap_word_write(node, remainder);
                uint32_t remaining = uni_heap_word_read(node + 4u) - needed;
                uni_heap_word_write(remainder + 4u, remaining);
                uni_heap_word_write(node, remainder);
                uni_heap_word_write(node + 4u, 0u - needed);
                (void)uni_heap_word_read(node);
                (void)uni_heap_word_read(node);
                return node + 8u;
            }
        }
        if (uni_heap_word_read(node) == 0u) return 0u;
        previous = node;
        node = uni_heap_word_read(node);
    }
}

/* Task pool stack. Preserve repeated index reads and modulo-u16 free;
 * the original free has no underflow guard or pointer validation. */
uint32_t uni_task_pool_index_read(void) { return hal_mem_read16(0x8C193444u); }
void uni_task_pool_index_write(uint32_t index) { hal_mem_write16(0x8C193444u, (uint16_t)index); }
uint32_t uni_task_pool_slot_read(uint32_t index) { return hal_mem_read32(0x8C193044u + index * 4u); }
void uni_task_pool_slot_write(uint32_t index, uint32_t task) { hal_mem_write32(0x8C193044u + index * 4u, task); }
uint32_t uni_8c079c7c(void)
{
    if (uni_task_pool_index_read() >= 256u) return 0u;
    uint32_t index = uni_task_pool_index_read();
    uni_task_pool_index_write(index + 1u);
    return uni_task_pool_slot_read(index);
}
void uni_8c079cb4(uint32_t task)
{
    uint32_t index = (uni_task_pool_index_read() - 1u) & 0xFFFFu;
    uni_task_pool_index_write(index);
    uni_task_pool_slot_write(index, task);
}

/* 0x8C079918 scheduler task creation body. Pool, heap, fill and name copy
 * are recovered C. This body is not runtime integrated.
 * Priority rejection is signed >=256, with no lower-bound check. */
uint32_t uni_8c079918(const uint32_t arguments[5], const UniSec4Calls *calls)
{
    (void)calls;
    uint32_t priority = arguments[2];
    if (priority < 0x80000000u && priority >= 256u) return 0u;
    uint32_t task = uni_8c079c7c();
    if (task == 0u) return 0u;
    uint32_t data = 0u;
    if (arguments[3] != 0u) {
        data = uni_8c079cd8(arguments[3]);
        if (data == 0u) {
            uni_8c079cb4(task);
            return 0u;
        }
        uni_8c022be0(data, 0u, arguments[3]);
    }
    uint32_t head = hal_mem_read32(0x8C18F444u + priority * 8u);
    uint32_t tail = hal_mem_read32(0x8C18F448u + priority * 8u);
    hal_mem_write32(task, 0u);
    hal_mem_write32(task + 8u, arguments[0]);
    hal_mem_write32(task + 12u, 0u);
    hal_mem_write32(task + 16u, data);
    hal_mem_write32(task + 28u, arguments[4]);
    hal_mem_write32(task + 4u, priority);
    hal_mem_write16(task + 32u, 0u);
    (void)uni_8c0fc9f4(task + 34u, arguments[1], 15u);
    hal_mem_write8(task + 49u, 0u);
    if (head == 0u) {
        head = task;
        hal_mem_write32(task + 20u, 0u);
        hal_mem_write32(task + 24u, 0u);
    } else {
        hal_mem_write32(task + 20u, 0u);
        hal_mem_write32(task + 24u, tail);
        hal_mem_write32(tail + 20u, task);
    }
    hal_mem_write32(0x8C18F444u + priority * 8u, head);
    hal_mem_write32(0x8C18F448u + priority * 8u, task);
    return task;
}

/* 0x8C084E28 transform dispatcher. Caller supplies its 16-byte guest
 * private frame, never a host pointer. Other callback types remain bridged.
 * Includes the original overwritten vector word and all local word stores. */
uint32_t uni_8c084e28(const uint32_t arguments[5], uint32_t scratch,
    const UniSec4Calls *calls)
{
    hal_mem_write16(scratch + 14u, (uint16_t)arguments[0]);
    hal_mem_write16(scratch + 12u, (uint16_t)arguments[1]);
    hal_mem_write16(scratch + 10u, (uint16_t)arguments[2]);
    hal_mem_write16(scratch + 8u, (uint16_t)arguments[3]);
    hal_mem_write16(scratch, hal_mem_read16(scratch + 12u));
    hal_mem_write16(scratch + 2u, hal_mem_read16(scratch + 10u));
    hal_mem_write16(scratch + 2u, hal_mem_read16(scratch + 8u));
    uint32_t type = hal_mem_read16(scratch + 14u) & 15u;
    uint32_t target = hal_mem_read32(0x8C12A850u + type * 4u);
    if (target == 0x8C084E96u)
        (void)uni_8c084e96(scratch, arguments[4], 1u);
    else (void)uni_sec4_original_call(calls, target, 3u, scratch, arguments[4], 1u);
    return 0xFFFFFFFFu;
}

/* 0x8C084E96 transform callback. Input vector is unused in this type. */
uint32_t uni_8c084e96(uint32_t vector, uint32_t record, uint32_t mode)
{
    (void)vector;
    if ((mode & 255u) == 1u) {
        hal_mem_write8(record + 1u, 0u);
        hal_mem_write8(record + 2u, 0xFFu);
        hal_mem_write8(record + 3u, 0xFFu);
        hal_mem_write8(record + 4u, 0xFFu);
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, 0u);
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
    }
    return 0u;
}

/* Transform records: initialize/copy selected fields, not whole structs. */
uint32_t uni_8c08da18(uint32_t record)
{
    hal_mem_write8(record + 0x10u, 1u);
    hal_mem_write8(record + 0x11u, 0u);
    hal_mem_write16(record + 8u, 0xFFFFu);
    hal_mem_write8(record + 0x12u, 0u);
    hal_mem_write16(record + 10u, 0u);
    hal_mem_write16(record + 12u, 0u);
    hal_mem_write16(record + 14u, 0u);
    for (uint32_t offset = 0x13u; offset <= 0x15u; ++offset)
        hal_mem_write8(record + offset, 0u);
    hal_mem_write32(record, 0u);
    for (uint32_t offset = 0x18u; offset <= 0x1Bu; ++offset)
        hal_mem_write8(record + offset, 0u);
    hal_mem_write8(record + 0x1Cu, 0xFFu);
    hal_mem_write16(record + 0x26u, 0u);
    return 0u;
}
uint32_t uni_8c08daae(uint32_t destination, uint32_t source)
{
    hal_mem_write8(destination + 0x11u, hal_mem_read8(source + 0x11u));
    hal_mem_write16(destination + 8u, hal_mem_read16(source + 8u));
    hal_mem_write8(destination + 0x12u, hal_mem_read8(source + 0x12u));
    for (uint32_t offset = 10u; offset <= 14u; offset += 2u)
        hal_mem_write16(destination + offset, hal_mem_read16(source + offset));
    for (uint32_t offset = 0x13u; offset <= 0x15u; ++offset)
        hal_mem_write8(destination + offset, hal_mem_read8(source + offset));
    hal_mem_write32(destination, hal_mem_read32(source));
    for (uint32_t offset = 0x18u; offset <= 0x1Cu; ++offset)
        hal_mem_write8(destination + offset, hal_mem_read8(source + offset));
    hal_mem_write16(destination + 0x26u, hal_mem_read16(source + 0x26u));
    return 0u;
}

/* 0x8C0CF0D8: context index from side/group descriptor fields. */
uint32_t uni_8c0cf0d8(uint32_t descriptor)
{
    return (((descriptor & 12u) >> 2u) * 3u + ((descriptor & 48u) >> 4u)) * 6u + 2u;
}
/* 0x8C0CF110: initialize the 15 addressed bytes with native write order. */
uint32_t uni_8c0cf110(uint32_t record, uint32_t selector)
{
    hal_mem_write8(record + 12u, (uint8_t)selector);
    hal_mem_write16(record + 6u, 0u);
    hal_mem_write16(record + 8u, 0u);
    for (uint32_t i = 0u; i < 3u; ++i) hal_mem_write16(record + i * 2u, 0u);
    hal_mem_write8(record + 13u, 0u);
    hal_mem_write8(record + 14u, 0u);
    hal_mem_write16(record + 10u, 0u);
    return 1u;
}

/* 0x8C08408C: clears exactly 0x8C bytes through the recovered byte fill. */
void uni_8c08408c(uint32_t actor)
{
    uni_8c022be0(actor, 0u, 0x8Cu);
}
void uni_8c0854e0(uint32_t record)
{
    hal_mem_write8(record, 0u);
    hal_mem_write8(record + 1u, 0u);
    for (uint32_t i = 2u; i < 6u; ++i) hal_mem_write8(record + i, 0xFFu);
    for (uint32_t i = 6u; i < 16u; i += 2u) hal_mem_write16(record + i, 0u);
}
uint32_t uni_8c08d9c8(uint32_t records, uint32_t count)
{
    /* Native loop bound is signed; negative counts execute no iterations. */
    for (uint32_t i = 0u; count < 0x80000000u && i < count; ++i) {
        (void)uni_8c08da18(records);
        uni_8c0854e0(records + 0x18u);
        records += 0x28u;
    }
    return 0u;
}

void uni_8c082330(uint32_t record)
{
    for (uint32_t i = 0x12u; i < 0x20u; ++i) hal_mem_write8(record + i, 0u);
    hal_mem_write16(record + 0xEu, 0u);
    hal_mem_write16(record + 0x10u, 0u);
}
void uni_8c0823c0(uint32_t record)
{
    hal_mem_write32(record, 0u);
    hal_mem_write32(record + 4u, 0u);
    hal_mem_write32(record + 8u, 0u);
    hal_mem_write16(record + 0xCu, 0u);
    hal_mem_write8(record + 0x22u, 0u);
    hal_mem_write16(record + 0x20u, 0xFFFFu);
    uni_8c082330(record);
}
/* 0x8C0B18F4: native rows overlap at their last word; retain repeated stores. */
void uni_8c0b18f4(uint32_t actor)
{
    hal_mem_write8(actor + 0x35Du, 0u);
    hal_mem_write8(actor + 0x35Fu, 0u);
    hal_mem_write8(actor + 0x35Cu, 0u);
    hal_mem_write8(actor + 0x36Du, 0u);
    hal_mem_write8(actor + 0x36Fu, 0u);
    hal_mem_write8(actor + 0x36Cu, 0u);
    hal_mem_write16(actor + 0x37Cu, 0u);
    hal_mem_write16(actor + 0x37Eu, 0u);
    hal_mem_write8(actor + 0x380u, 0u);
    hal_mem_write8(actor + 0x381u, 0u);
    for (uint32_t row = 0u; row < 4u; ++row)
        for (uint32_t col = 0u; col < 4u; ++col)
            hal_mem_write16(actor + 0x382u + row * 6u + col * 2u, 0u);
    hal_mem_write16(actor + 0x39Au, 0u);
    hal_mem_write16(actor + 0x39Cu, 0u);
    hal_mem_write8(actor + 0x39Eu, 0u);
    hal_mem_write8(actor + 0x39Fu, 0u);
    hal_mem_write8(actor + 0x3A0u, 0u);
    hal_mem_write8(actor + 0x3A1u, 0u);
    hal_mem_write8(actor + 0x3A2u, 0u);
    hal_mem_write16(actor + 0x3A4u, 0u);
    hal_mem_write16(actor + 0x3A4u, hal_mem_read16(actor + 0x3A4u) | 0x20u);
    hal_mem_write8(actor + 0x3A6u, 0u);
}

void uni_8c07f328(uint32_t actor)
{
    hal_mem_write8(actor + 0x3E8u, 0u);
    hal_mem_write8(actor + 0x3E9u, 0u);
    for (uint32_t i = 0u; i < 2u; ++i) {
        uint32_t record = actor + 0x3B0u + i * 0x1Cu;
        hal_mem_write8(record + 0x10u, 0x0u);
        hal_mem_write8(record + 0x11u, 0x0u);
        hal_mem_write8(record + 0x12u, 0x0u);
        hal_mem_write8(record + 0x13u, 0x0u);
        hal_mem_write16(record + 0xEu, 0x0u);
        hal_mem_write8(record + 0x14u, 0x0u);
        hal_mem_write32(record + 0x0u, 0x0u);
        hal_mem_write32(record + 0x4u, 0x0u);
        hal_mem_write16(record + 0x8u, 0xFFFFu);
        hal_mem_write16(record + 0xAu, 0xFFFFu);
        hal_mem_write16(record + 0xCu, 0x0u);
        hal_mem_write16(actor + 0x3B0u + i * 0x1Cu + 0x16u, 0u);
        hal_mem_write8(actor + 0x3B0u + i * 0x1Cu + 0x18u, 0u);
    }
}
void uni_8c0aae3e(uint32_t actor)
{
    hal_mem_write8(actor + 0x540u, 0u);
    hal_mem_write8(actor + 0x55Cu, 0u);
    for (uint32_t i = 0u; i < 6u; ++i) {
        hal_mem_write32(actor + 0x544u + i * 4u, 0u);
        hal_mem_write32(actor + 0x560u + i * 4u, 0u);
    }
}
void uni_8c0aaeac(uint32_t actor)
{
    hal_mem_write16(actor + 0x50Cu, 0u);
    hal_mem_write32(actor + 0x510u, 0u);
    hal_mem_write32(actor + 0x518u, 0u);
    hal_mem_write32(actor + 0x51Cu, 0u);
    uni_8c022be0(actor + 0x520u, 0u, 0x10u);
    hal_mem_write32(actor + 0x530u, 0x0u);
    hal_mem_write16(actor + 0x534u, 0x0u);
    hal_mem_write32(actor + 0x538u, 0x0u);
    hal_mem_write16(actor + 0x53Cu, 0x0u);
    hal_mem_write8(actor + 0x57Cu, 0xFFu);
    hal_mem_write8(actor + 0x57Fu, 0x0u);
    uni_8c0aae3e(actor);
}

void uni_8c079474(uint32_t actor)
{
    hal_mem_write16(actor + 0x4A6u, 0x0u);
    hal_mem_write16(actor + 0x4A8u, 0x0u);
    hal_mem_write16(actor + 0x4AAu, 0x0u);
    hal_mem_write16(actor + 0x4ACu, 0x0u);
    hal_mem_write16(actor + 0x4AEu, 0x0u);
    hal_mem_write16(actor + 0x4B0u, 0x0u);
    hal_mem_write16(actor + 0x4B2u, 0x0u);
    hal_mem_write16(actor + 0x4B4u, 0x0u);
    hal_mem_write16(actor + 0x4B6u, 0x0u);
    hal_mem_write16(actor + 0x4B8u, 0x0u);
    hal_mem_write16(actor + 0x4BAu, 0x0u);
    hal_mem_write16(actor + 0x4BCu, 0x0u);
    hal_mem_write16(actor + 0x4BEu, 0x0u);
    hal_mem_write16(actor + 0x4C0u, 0x0u);
    hal_mem_write16(actor + 0x4C2u, 0x0u);
    hal_mem_write16(actor + 0x4C4u, 0x0u);
    hal_mem_write16(actor + 0x4C6u, 0x0u);
    hal_mem_write16(actor + 0x4C8u, 0x0u);
    hal_mem_write16(actor + 0x4CAu, 0x0u);
    hal_mem_write16(actor + 0x4CCu, 0x0u);
    hal_mem_write16(actor + 0x4CEu, 0x0u);
    hal_mem_write16(actor + 0x4D0u, 0x0u);
    hal_mem_write16(actor + 0x4D2u, 0x0u);
    hal_mem_write16(actor + 0x4D4u, 0x0u);
    hal_mem_write16(actor + 0x4D6u, 0x0u);
    hal_mem_write16(actor + 0x4D8u, 0x0u);
    for (uint32_t row = 0u; row < 2u; ++row)
        for (uint32_t col = 0u; col < 3u; ++col)
            hal_mem_write16(actor + 0x4DAu + row * 6u + col * 2u, 0u);
    hal_mem_write8(actor + 0x4E6u, 0x0u);
    hal_mem_write8(actor + 0x4E7u, 0x0u);
    hal_mem_write8(actor + 0x4E8u, 0x0u);
    hal_mem_write8(actor + 0x4E9u, 0x0u);
    hal_mem_write8(actor + 0x4EAu, 0x0u);
    hal_mem_write8(actor + 0x4EBu, 0x0u);
    hal_mem_write16(actor + 0x4ECu, 0x0u);
    hal_mem_write16(actor + 0x4EEu, 0x0u);
}
void uni_8c0e23bc(uint32_t actor)
{
    hal_mem_write32(actor + 0x208u, 0x0u);
    hal_mem_write16(actor + 0x20Cu, 0x0u);
    hal_mem_write16(actor + 0x20Eu, 0x0u);
    hal_mem_write8(actor + 0x210u, 0x0u);
    hal_mem_write8(actor + 0x211u, 0x0u);
    hal_mem_write32(actor + 0x214u, 0x1u);
    hal_mem_write32(actor + 0x218u, 0x1u);
    hal_mem_write8(actor + 0x21Cu, 0xFFu);
    hal_mem_write32(actor + 0x220u, 0x0u);
    hal_mem_write16(actor + 0x224u, 0x0u);
    hal_mem_write16(actor + 0x226u, 0x0u);
    hal_mem_write32(actor + 0x230u, 0x0u);
    hal_mem_write16(actor + 0x234u, 0x0u);
    hal_mem_write32(actor + 0x238u, 0x0u);
    hal_mem_write32(actor + 0x23Cu, 0x0u);
    hal_mem_write16(actor + 0x240u, 0x0u);
    hal_mem_write16(actor + 0x242u, 0x0u);
    hal_mem_write16(actor + 0x244u, 0x0u);
    hal_mem_write16(actor + 0x228u, 0x0u);
    hal_mem_write16(actor + 0x22Au, 0x0u);
    hal_mem_write16(actor + 0x248u, 0x0u);
    hal_mem_write16(actor + 0x24Au, 0x0u);
    hal_mem_write16(actor + 0x22Cu, 0x0u);
    hal_mem_write8(actor + 0x254u, 0x0u);
    hal_mem_write16(actor + 0x24Cu, 0x0u);
    hal_mem_write8(actor + 0x25Eu, 0x0u);
    hal_mem_write8(actor + 0x25Fu, 0x0u);
    hal_mem_write8(actor + 0x260u, 0x0u);
}
void uni_8c095b80(uint32_t actor)
{
    uint32_t record = actor + 0x3F0u;
    hal_mem_write16(actor + 0xF2u, 0xFFFFu);
    hal_mem_write16(record + 0x4Au, 0x0u);
    for (uint32_t i = 0u; i < 13u; ++i) hal_mem_write16(record + 0x24u + i * 2u, 0u);
    hal_mem_write32(record + 0x20u, 0x0u);
    for (uint32_t i = 0u; i < 4u; ++i) hal_mem_write16(record + 0x16u + i * 2u, 0u);
    hal_mem_write8(record + 0x48u, 0x3u);
    hal_mem_write32(record + 0x8u, 0x0u);
    hal_mem_write16(record + 0x40u, 0x0u);
    hal_mem_write16(record + 0x42u, 0x0u);
    hal_mem_write32(record + 0xCu, 0x0u);
    hal_mem_write32(record + 0x0u, 0x0u);
    hal_mem_write32(record + 0x4u, 0x0u);
    hal_mem_write16(record + 0x3Eu, 0x0u);
    hal_mem_write16(record + 0x14u, 0x0u);
    for (uint32_t i = 0u; i < 2u; ++i) hal_mem_write16(record + 0x10u + i * 2u, 0u);
    hal_mem_write16(record + 0x44u, 0x0u);
    hal_mem_write16(record + 0x46u, 0x0u);
    hal_mem_write16(record + 0x7Cu, 0x0u);
    for (uint32_t i = 0u; i < 8u; ++i) {
        hal_mem_write16(record + 0x4Cu + i * 6u, 0u);
        hal_mem_write16(record + 0x4Eu + i * 6u, 0u);
        hal_mem_write16(record + 0x50u + i * 6u, 0u);
    }
    for (uint32_t i = 0u; i < 2u; ++i) hal_mem_write32(record + 0x80u + i * 4u, 0u);
    for (uint32_t i = 0u; i < 2u; ++i) hal_mem_write32(record + 0x88u + i * 4u, 0u);
}

/* Configuration leaves: ordered external stores, no return-register contract. */
void uni_8c079108(uint32_t actor)
{
    hal_mem_write16(actor + 0x4F8u, 0u);
    hal_mem_write16(actor + 0x4FAu, 0u);
    hal_mem_write16(actor + 0x4F6u, 0u);
}
void uni_8c0849a0(uint32_t record)
{
    hal_mem_write16(record, 0u);
    hal_mem_write16(record + 2u, 0u);
    hal_mem_write16(record + 4u, 0u);
    hal_mem_write32(record + 8u, 0u);
    hal_mem_write32(record + 12u, 0u);
}
void uni_8c0dc5dc(uint32_t actor)
{
    hal_mem_write32(actor + 0xF8u, 0u);
    hal_mem_write8(actor + 0xFCu, 0u);
    for (uint32_t i = 0u; i < 32u; ++i) {
        uint32_t record = actor + 0x100u + i * 8u;
        hal_mem_write16(record + 4u, 0u);
        hal_mem_write16(record, 0u);
        hal_mem_write16(record + 2u, 0u);
        hal_mem_write16(record + 6u, 0u);
    }
}
void uni_8c0c5fe0(uint32_t actor)
{
    hal_mem_write8(actor + 0x59Cu, hal_mem_read8(actor + 0x59Cu) & 0x18u);
    hal_mem_write8(actor + 0x5A8u, 0u);
    for (uint32_t i = 0u; i < 4u; ++i)
        hal_mem_write16(actor + 0x5ACu + i * 12u, 0xFFu);
    hal_mem_write32(actor + 0x5A0u, 0xFFFFFFFFu);
    hal_mem_write8(actor + 0x59Cu, hal_mem_read8(actor + 0x59Cu) & 0xFDu);
    hal_mem_write32(actor + 0x5A4u, 0u);
}

/* 0x8C07961E: preserve external store/call order, including descriptor reread
 * after the first initializer. All initialization bodies use recovered C.
 * Semantic body only: private stack, ABI and cycle accounting are pending. */
void uni_8c07961e(uint32_t descriptor, uint32_t selector, uint32_t actor,
    const UniSec4Calls *calls)
{
    (void)calls;
    hal_mem_write32(actor + 0xDCu, descriptor);
    hal_mem_write16(actor + 0xEAu, (uint16_t)selector);
    hal_mem_write16(actor + 0xECu, 0u);
    hal_mem_write16(actor + 0xF0u, 0xFFFFu);
    hal_mem_write16(actor + 0xF2u, 0xFFFFu);
    hal_mem_write16(actor + 0xF4u, 0xFFFFu);
    hal_mem_write8(actor + 0xF6u, 0xFFu);
    hal_mem_write8(actor + 0xF7u, 0u);
    hal_mem_write16(actor + 0x5E2u, 0u);
    for (uint32_t i = 0u; i < 3u; ++i)
        hal_mem_write32(actor + 0x48Cu + i * 4u, 0u);
    for (uint32_t i = 0u; i < 3u; ++i)
        hal_mem_write32(actor + 0x498u + i * 4u, 0u);
    hal_mem_write8(actor + 0x4F0u, 0u);
    uni_8c07f328(actor);
    uint32_t index = uni_8c0cf0d8(hal_mem_read32(actor + 0xDCu));
    (void)uni_8c0cf110(actor + 0x28Cu, index);
    (void)uni_8c08d9c8(actor + 0x29Cu, 3u);
    uni_8c0823c0(actor + 0x268u);
    uni_8c08408c(actor);
    uni_8c0aaeac(actor);
    uni_8c0c5fe0(actor);
    uni_8c095b80(actor);
    uni_8c0dc5dc(actor);
    uni_8c0e23bc(actor);
    uni_8c079108(actor);
    uni_8c0b18f4(actor);
    uni_8c079474(actor);
    uni_8c0849a0(actor + 0x5F8u);
}

/* 0x8C0B0CCC actor initialization, single precision. Body recovered;
 * initialization/context/transform callees remain explicit bridges.
 * Body differential passed on controlled callees; runtime ABI is pending. */
uint32_t uni_actor_init_read8(uint32_t address) { return hal_mem_read8(address); }
void uni_actor_init_write8(uint32_t address, uint32_t value) { hal_mem_write8(address, (uint8_t)value); }
uint32_t uni_actor_init_read16(uint32_t address) { return hal_mem_read16(address); }
void uni_actor_init_write16(uint32_t address, uint32_t value) { hal_mem_write16(address, (uint16_t)value); }
uint32_t uni_actor_init_read32(uint32_t address) { return hal_mem_read32(address); }
void uni_actor_init_write32(uint32_t address, uint32_t value) { hal_mem_write32(address, (uint32_t)value); }
void uni_8c0b0ccc(uint32_t context, uint32_t source, uint32_t flags,
    const UniSec4Calls *calls)
{
    uint32_t actor = uni_actor_init_read32(context + 16u);
    if (source != 0u) {
        uint32_t descriptor = (uni_actor_init_read32(source + 0xDCu) & 63u) | flags;
        uint32_t selector = uni_actor_init_read16(source + 0xEAu);
        selector = selector < 0x8000u ? selector : selector | 0xFFFF0000u;
        uni_8c07961e(descriptor, selector, actor, calls);
        uni_actor_init_write32(actor + 0xE4u, uni_actor_init_read32(source + 0xE4u) & 63u);
        uni_actor_init_write32(actor + 0xE4u, uni_actor_init_read32(actor + 0xE4u) | flags);
        uni_actor_init_write8(actor + 0x5F1u, uni_actor_init_read8(source + 0x5F1u));
        uni_actor_init_write32(actor + 0x90u, uni_actor_init_read32(source + 0x90u));
        uni_actor_init_write32(actor + 0x94u, uni_actor_init_read32(source + 0x94u));
        uni_actor_init_write8(actor + 0x8Cu, uni_actor_init_read8(source + 0x8Cu));
        uni_actor_init_write8(actor + 0x8Cu, (uint8_t)(uni_actor_init_read8(actor + 0x8Cu) | 0x3Cu));
        uni_actor_init_write16(actor, uni_actor_init_read16(source));
        uni_actor_init_write16(actor + 2u, uni_actor_init_read16(source + 2u));
        uni_actor_init_write32(actor + 0x48u, 0u);
        uni_actor_init_write32(actor + 0x4Cu, 0u);
        uint32_t factor_bits = uni_actor_init_read32(0x8C0B0E08u);
        uint32_t base_bits = uni_actor_init_read32(source + 4u);
        float factor, base;
        memcpy(&factor, &factor_bits, sizeof factor);
        memcpy(&base, &base_bits, sizeof base);
        volatile float sum = base + factor;
        float stored_sum = sum;
        memcpy(&base_bits, &stored_sum, sizeof base_bits);
        uni_actor_init_write32(actor + 4u, base_bits);
        uni_actor_init_write8(actor + 8u, 1u);
        uint32_t orientation = uni_actor_init_read8(actor + 8u);
        float offset = uni_8c08d170(uni_actor_init_read32(actor + 0xDCu), orientation);
        memcpy(&base_bits, &offset, sizeof base_bits);
        uni_actor_init_write32(actor + 4u, base_bits);
        uni_actor_init_write16(actor + 0x5E2u, uni_actor_init_read16(source + 0x5E2u));
        uni_actor_init_write32(actor + 0x9Cu, uni_actor_init_read32(source + 0x9Cu));
        uni_actor_init_write32(actor + 0xA0u, uni_actor_init_read32(source + 0xA0u));
        uni_actor_init_write32(actor + 0xA4u, 0u);
        uni_actor_init_write32(actor + 0xA8u, uni_actor_init_read32(source + 0xA8u));
        for (uint32_t i = 0u; i < 4u; ++i) {
            uni_actor_init_write32(actor + 0xB4u + i * 4u, uni_actor_init_read32(source + 0xB4u + i * 4u));
            uni_actor_init_write32(actor + 0xC4u + i * 4u, uni_actor_init_read32(source + 0xC4u + i * 4u));
        }
        uni_actor_init_write32(actor + 0xACu, uni_actor_init_read32(source + 0xACu));
        uni_actor_init_write16(actor + 0xD4u, uni_actor_init_read16(source + 0xD4u));
        uni_actor_init_write16(actor + 0xD6u, uni_actor_init_read16(source + 0xD6u));
        uni_actor_init_write8(actor + 0xD8u, uni_actor_init_read8(source + 0xD8u));
        uni_actor_init_write8(actor + 0xD9u, uni_actor_init_read8(source + 0xD9u));
        uint32_t resolved = uni_8c0cf0d8(uni_actor_init_read32(source + 0xDCu));
        (void)uni_8c0cf110(actor + 0x28Cu, resolved);
        for (uint32_t i = 0u; i < 3u; ++i) {
            uint32_t transform = actor + 0x29Cu + i * 0x28u;
            (void)uni_8c08daae(transform, source + 0x29Cu + i * 0x28u);
            uint32_t arguments[5] = {1u, 0u, 0u, 0u, transform + 0x18u};
            if (calls->transform_scratch != 0u)
                (void)uni_8c084e28(arguments, calls->transform_scratch, calls);
            else (void)calls->invoke_many(calls->context, 0x8C084E28u, 5u, arguments);
        }
        uni_actor_init_write32(actor + 0x5F4u, source);
        uint32_t selected;
        if ((uni_actor_init_read32(actor + 0xDCu) & 0x01E03C00u) != 0u &&
            (uni_actor_init_read16(actor + 0x5E2u) & 0x8000u) != 0u) {
            selected = uni_actor_init_read16(actor + 0x5E2u) & 63u;
        } else if ((uni_actor_init_read32(actor + 0xDCu) & 0x01E08000u) != 0u) {
            uint32_t parent = uni_8c0a3806(uni_actor_init_read32(actor + 0xDCu));
            selected = uni_actor_init_read32(parent + 0xDCu);
        } else selected = uni_actor_init_read32(actor + 0xDCu);
        resolved = uni_8c0cf0d8(selected);
        (void)uni_8c0cf110(actor + 0x28Cu, resolved);
    } else {
        uni_8c07961e(0x10000u, 0x30u, actor, calls);
        uni_actor_init_write8(actor + 0x5F1u, 0u);
        uni_actor_init_write32(actor + 0x90u, 0x40000000u);
        uni_actor_init_write32(actor + 0x94u, 0x40000000u);
        uni_actor_init_write8(actor + 0x8Cu, 0u);
        uni_actor_init_write16(actor, 0x140u);
        uni_actor_init_write16(actor + 2u, 0xF0u);
        uni_actor_init_write32(actor + 0x48u, 0u);
        uni_actor_init_write32(actor + 0x4Cu, 0u);
        uni_actor_init_write8(actor + 8u, 9u);
        uint32_t orientation = uni_actor_init_read8(actor + 8u);
        float offset = uni_8c08d170(uni_actor_init_read32(actor + 0xDCu), orientation);
        uint32_t bits;
        memcpy(&bits, &offset, sizeof bits);
        uni_actor_init_write32(actor + 4u, bits);
        uni_actor_init_write8(actor + 0x298u, 0x26u);
        uni_actor_init_write32(actor + 0xA4u, 0u);
        uni_actor_init_write32(actor + 0xA0u, 0x8C12F154u);
        uni_actor_init_write32(actor + 0x9Cu, 0u);
        for (uint32_t i = 0u; i < 4u; ++i) {
            uni_actor_init_write32(actor + 0xB4u + i * 4u, 0xFFFFFFu);
            uni_actor_init_write32(actor + 0xC4u + i * 4u, 0u);
        }
        uni_actor_init_write32(actor + 0xACu, 0u);
        uni_actor_init_write8(actor + 0xD9u, 0u);
        uni_actor_init_write32(actor + 0xA8u, 1u);
        for (uint32_t i = 0u; i < 3u; ++i)
            (void)uni_8c08da18(actor + 0x29Cu + i * 0x28u);
        uni_actor_init_write32(actor + 0x5F4u, 0u);
    }
}

/* 0x8C0B1370: orient low-word offsets relative to the source. Re-read
 * orientation for each axis; writes can alias subsequent source reads. */
uint32_t uni_placement_orient_word(uint32_t raw, uint32_t positive)
{
    raw &= 0xFFFFu;
    uint32_t value = raw < 0x8000u ? raw : raw | 0xFFFF0000u;
    return positive != 0u ? value : 0u - value;
}
void uni_8c0b1370(uint32_t actor, uint32_t source)
{
    if (actor == 0u || source == 0u) return;
    uint32_t flags = hal_mem_read8(source + 0x8Cu);
    uint32_t x = uni_placement_orient_word(hal_mem_read16(actor + 0x5ECu), flags & 2u);
    x &= 0xFFFFu;
    flags = hal_mem_read8(source + 0x8Cu);
    uint32_t y = uni_placement_orient_word(hal_mem_read16(actor + 0x5EEu), flags & 1u);
    y &= 0xFFFFu;
    hal_mem_write16(actor, (uint16_t)(x + hal_mem_read16(source)));
    hal_mem_write16(actor + 2u, (uint16_t)(hal_mem_read16(source + 2u) + y));
    hal_mem_write32(actor + 0x48u, 0u);
    hal_mem_write32(actor + 0x4Cu, 0u);
}

/* 0x8C0B16D4 effect allocation wrapper. Task allocation, initialization
 * body and placement are C; initialization callees remain explicit. */
uint32_t uni_8c0b16d4(const uint32_t arguments[6], const UniSec4Calls *calls)
{
    uint32_t source = arguments[5];
    uint32_t side = source == 0u ? 0u : (hal_mem_read32(source + 0xDCu) & 12u) >> 2u;
    uint32_t allocation[5] = {arguments[2], 0x8C111628u, side + 45u,
        0x60Cu, arguments[0]};
    uint32_t context = uni_8c079918(allocation, calls);
    if (context == 0u) return 0u;
    uint32_t actor = hal_mem_read32(context + 16u);
    hal_mem_write32(actor + 0x5DCu, context);
    uni_8c0b0ccc(context, source, arguments[1], calls);
    if (source != 0u) {
        hal_mem_write16(actor + 0x5ECu, (uint16_t)arguments[3]);
        hal_mem_write16(actor + 0x5EEu, (uint16_t)arguments[4]);
        uni_8c0b1370(actor, source);
    }
    return context;
}

/* 0x8C079E08: free/coalesce a known heap block. Preserve native re-reads;
 * unknown pointers or cycles have no added guard in the original. */
void uni_8c079e08(uint32_t data)
{
    if (data == 0u) return;
    uint32_t block = data - 8u;
    uint32_t previous = uni_heap_word_read(0x8C213C50u);
    uint32_t node = previous;
    while (node != block) {
        /* Native reads next for a private self-loop counter before traversal. */
        (void)uni_heap_word_read(node);
        previous = node;
        node = uni_heap_word_read(node);
    }
    if ((uni_heap_word_read(block + 4u) & 0x80000000u) != 0u) {
        uint32_t size = uni_heap_word_read(block + 4u);
        uni_heap_word_write(block + 4u, 0u - size);
    }
    uint32_t previous_size = uni_heap_word_read(previous + 4u);
    if (previous + previous_size == block) {
        previous_size = uni_heap_word_read(previous + 4u);
        if (previous_size != 0u && previous_size < 0x80000000u) {
            uni_heap_word_write(previous, uni_heap_word_read(block));
            uint32_t size = uni_heap_word_read(block + 4u);
            previous_size = uni_heap_word_read(previous + 4u);
            uni_heap_word_write(previous + 4u, previous_size + size);
            block = previous;
        }
    }
    uint32_t size = uni_heap_word_read(block + 4u);
    uint32_t next = uni_heap_word_read(block);
    if (block + size == next) {
        next = uni_heap_word_read(block);
        uint32_t next_size = uni_heap_word_read(next + 4u);
        if (next_size != 0u && next_size < 0x80000000u) {
            next = uni_heap_word_read(block);
            size = uni_heap_word_read(block + 4u);
            next_size = uni_heap_word_read(next + 4u);
            uni_heap_word_write(block + 4u, next_size + size);
            next = uni_heap_word_read(block);
            uni_heap_word_write(block, uni_heap_word_read(next));
        }
    }
}

/* 0x8C079A54: unlink and return a task to the pool. Heap release uses C;
 * the already-destroyed diagnostic remains an explicit native call. */
void uni_8c079a54(uint32_t task, const UniSec4Calls *calls)
{
    if (hal_mem_read16(task + 0x20u) == 0xFFFFu) {
        (void)uni_sec4_original_call(calls, 0x8C0950EEu, 0u, 0u, 0u, 0u);
        return;
    }
    uint32_t priority = hal_mem_read32(task + 4u);
    uint32_t head = hal_mem_read32(0x8C18F444u + priority * 8u);
    uint32_t tail = hal_mem_read32(0x8C18F448u + priority * 8u);
    if (hal_mem_read32(task + 16u) != 0u) {
        uint32_t data = hal_mem_read32(task + 16u);
        uni_8c079e08(data);
    }
    if (head == tail) {
        head = 0u;
        tail = 0u;
    } else if (task == head) {
        head = hal_mem_read32(task + 20u);
        hal_mem_write32(head + 24u, 0u);
    } else if (task == tail) {
        tail = hal_mem_read32(task + 24u);
        hal_mem_write32(tail + 20u, 0u);
    } else {
        uint32_t previous = hal_mem_read32(task + 24u);
        uint32_t next = hal_mem_read32(task + 20u);
        hal_mem_write32(previous + 20u, next);
        next = hal_mem_read32(task + 20u);
        previous = hal_mem_read32(task + 24u);
        hal_mem_write32(next + 24u, previous);
    }
    hal_mem_write16(task + 32u, 0xFFFFu);
    hal_mem_write32(0x8C18F444u + priority * 8u, head);
    hal_mem_write32(0x8C18F448u + priority * 8u, tail);
    uni_8c079cb4(task);
}

uint32_t uni_projectile_slot_read(uint32_t side, uint32_t slot)
{
    return hal_mem_read32(0x8C27CC54u + side * 0x1F8u + slot * 4u);
}
uint32_t uni_8c0b114c(uint32_t descriptor)
{
    uint32_t side = (descriptor & 12u) >> 2u;
    uint32_t available = 0u;
    for (uint32_t i = 0u; i < 8u; ++i)
        if (uni_projectile_slot_read(side, i) == 0u) ++available;
    return available;
}
uint32_t uni_8c0b11a6(uint32_t descriptor)
{
    uint32_t side = (descriptor & 12u) >> 2u;
    for (uint32_t i = 0u; i < 8u; ++i)
        if (uni_projectile_slot_read(side, i) == 0u) return i;
    return 0xFFFFFFFFu;
}

/* 0x8C0B13FC: projectile/control task allocation. Task destruction uses recovered C with
 * native heap-release/diagnostic calls; slot/task/init/placement use C.
 * Controlled body differential passed; not yet connected to A003. */
uint32_t uni_8c0b13fc(const uint32_t args[7], const UniSec4Calls *calls)
{
    uint32_t source = args[6];
    uint32_t side = 0u;
    if (source != 0u) {
        side = (hal_mem_read32(source + 0xDCu) & 12u) >> 2u;
        uint32_t descriptor = hal_mem_read32(source + 0xDCu);
        uint32_t available = uni_8c0b114c(descriptor);
        if ((available & 0xFFFFu) == 0u) return 0u;
    }
    uint32_t control_args[5] = {args[2], 0x8C111618u,
        hal_mem_read32(0x8C12C0F4u + side * 4u), 0x60Cu, args[0]};
    uint32_t control = uni_8c079918(control_args, calls);
    uint32_t projectile_args[5] = {args[3], 0x8C111620u,
        hal_mem_read32(0x8C12C104u + side * 4u), 0u, args[0]};
    /* Native always attempts the second allocation, even if the first fails. */
    uint32_t projectile = uni_8c079918(projectile_args, calls);
    if (control == 0u || projectile == 0u) {
        if (control != 0u)
            uni_8c079a54(control, calls);
        if (projectile != 0u)
            uni_8c079a54(projectile, calls);
        return 0u;
    }
    uint32_t slot = 0xFFFFFFFFu;
    if (source != 0u) {
        uint32_t descriptor = hal_mem_read32(source + 0xDCu);
        slot = uni_8c0b11a6(descriptor) & 0xFFFFu;
        if (slot >= 0x8000u) slot |= 0xFFFF0000u;
        hal_mem_write32(0x8C27CC54u + side * 0x1F8u + slot * 4u, control);
        hal_mem_write32(0x8C27CC74u + side * 0x1F8u + slot * 4u, projectile);
    }
    hal_mem_write32(projectile + 16u, hal_mem_read32(control + 16u));
    uint32_t actor = hal_mem_read32(projectile + 16u);
    hal_mem_write32(actor + 0x5DCu, projectile);
    hal_mem_write8(actor + 0x5E4u, (uint8_t)slot);
    hal_mem_write16(actor + 0x5E0u, 0u);
    uni_8c0b0ccc(projectile, source, args[1], calls);
    if (source != 0u) {
        hal_mem_write16(actor + 0x5ECu, (uint16_t)args[4]);
        hal_mem_write16(actor + 0x5EEu, (uint16_t)args[5]);
        uni_8c0b1370(actor, source);
        if (args[0] != 0u) {
            uint32_t parent_actor = hal_mem_read32(args[0] + 16u);
            uint32_t descriptor = hal_mem_read32(source + 0xDCu) & 63u;
            if (descriptor != (hal_mem_read32(parent_actor + 0xDCu) & 63u)) {
                hal_mem_write16(actor + 0x5E2u, (uint16_t)descriptor);
                hal_mem_write16(actor + 0x5E2u, hal_mem_read16(actor + 0x5E2u) | 0x8000u);
            }
        }
    }
    return projectile;
}

/* 0x8C095D36: reset only the action state fields addressed by the guest. */
void uni_8c095d36(uint32_t actor)
{
    uint32_t record = actor + 0x3F0u;
    hal_mem_write16(actor + 0xF2u, 0xFFFFu);
    hal_mem_write8(record + 0x48u, 3u);
    hal_mem_write32(record + 8u, 0u);
    hal_mem_write32(record + 12u, 0u);
    for (uint32_t offset = 0x3Eu; offset <= 0x46u; offset += 2u)
        hal_mem_write16(record + offset, 0u);
    for (uint32_t i = 0u; i < 13u; ++i)
        hal_mem_write16(record + 0x24u + i * 2u, 0u);
    hal_mem_write32(record + 0x20u, 0u);
    hal_mem_write16(record + 0x7Cu, 0u);
    for (uint32_t i = 0u; i < 8u; ++i) {
        hal_mem_write16(record + 0x4Cu + i * 6u, 0u);
        hal_mem_write16(record + 0x4Eu + i * 6u, 0u);
        hal_mem_write16(record + 0x50u + i * 6u, 0u);
    }
}
uint32_t uni_8c0a3836(uint32_t descriptor)
{
    uint32_t context = uni_descriptor_opponent_context(descriptor);
    return context == 0u ? 0u : hal_mem_read32(context + 16u);
}

/* 0x8C0BC976: caller owns the native 16-byte guest local frame. If no
 * bank flag matches, the original consumes the existing word at scratch+4. */
uint32_t uni_8c0bc976(uint32_t descriptor, uint32_t selector, uint32_t variant,
    uint32_t scratch)
{
    hal_mem_write32(scratch + 12u, descriptor);
    hal_mem_write16(scratch + 10u, (uint16_t)selector);
    hal_mem_write8(scratch + 9u, (uint8_t)variant);
    uint32_t row = hal_mem_read8(0x8C35B058u + hal_mem_read16(scratch + 10u));
    hal_mem_write8(scratch + 8u, (uint8_t)row);
    static const uint32_t masks[] = {0x8300u, 0x600C00u, 0x1803000u};
    static const uint32_t tables[] = {0x8C35B204u, 0x8C35B20Cu, 0x8C35B214u};
    for (unsigned i = 0u; i < 3u; ++i) {
        if ((hal_mem_read32(scratch + 12u) & masks[i]) != 0u) {
            row = hal_mem_read8(scratch + 8u);
            uint32_t base = hal_mem_read32(tables[i] + row * 0x98u);
            hal_mem_write32(scratch + 4u, base);
        }
    }
    variant = hal_mem_read8(scratch + 9u);
    uint32_t base = hal_mem_read32(scratch + 4u);
    uint32_t offset = hal_mem_read16(base + variant * 2u);
    hal_mem_write16(scratch + 2u, (uint16_t)offset);
    if (offset == 0xFFFFu) {
        offset = hal_mem_read16(base);
        hal_mem_write16(scratch + 2u, (uint16_t)offset);
    }
    offset = hal_mem_read16(scratch + 2u);
    base = hal_mem_read32(scratch + 4u);
    if (kofxi_sec4_lookup_trace)
        kofxi_sec4_lookup_trace(descriptor, selector, variant,
            hal_mem_read32(scratch + 12u), base, hal_mem_read8(scratch + 8u),
            base + offset, hal_mem_read16(base));
    return base + offset;
}

/* Traza de la carga de animación (0x8C079176).  La rellena la sonda UNI. */
void (*kofxi_anim_load_trace)(uint32_t actor, uint32_t action, uint32_t table,
    uint32_t descriptor, uint32_t selector, uint32_t variant) = 0;

/* Traza del lector de Sec4 (0x8C0BCC3A).  La rellena la sonda UNI cuando se
 * pide con KOFXI_UNI_SEC4_TRACE; si es nula, la ruta normal no cambia. */
void (*kofxi_sec4_lookup_trace)(uint32_t descriptor, uint32_t selector,
    uint32_t variant, uint32_t scratch_descriptor, uint32_t scratch_base,
    uint32_t scratch_row, uint32_t result, uint32_t entries) = 0;

/* 0x8C0BCC3A: script stream lookup with the guest's existing private frame. */
uint32_t uni_8c0bcc3a(uint32_t descriptor, uint32_t selector,
    uint32_t variant, uint32_t scratch)
{
    hal_mem_write32(scratch + 12u, descriptor);
    hal_mem_write16(scratch + 10u, (uint16_t)selector);
    hal_mem_write8(scratch + 9u, (uint8_t)variant);
    uint32_t row = hal_mem_read8(0x8C35B058u + hal_mem_read16(scratch + 10u));
    hal_mem_write8(scratch + 8u, (uint8_t)row);
    static const uint32_t masks[] = {0x8300u, 0x600C00u};
    static const uint32_t tables[] = {0x8C35B238u, 0x8C35B23Cu};
    for (unsigned i = 0u; i < 2u; ++i) {
        if ((hal_mem_read32(scratch + 12u) & masks[i]) != 0u) {
            row = hal_mem_read8(scratch + 8u);
            hal_mem_write32(scratch + 4u, hal_mem_read32(tables[i] + row * 0x98u));
        }
    }
    if ((hal_mem_read32(scratch + 12u) & 0x1803000u) != 0u) {
        /* Traza opcional del lector de Sec4: el bloque de flags 0x1803000 deja
         * la animación a cero.  El registro dice que se consultó y con qué
         * descriptor, para atribuirlo a un personaje. */
        if (kofxi_sec4_lookup_trace)
            kofxi_sec4_lookup_trace(descriptor, selector, variant,
                hal_mem_read32(scratch + 12u), hal_mem_read32(scratch + 4u),
                hal_mem_read8(scratch + 8u), 0u, 0u);
        return 0u;
    }
    uint32_t base = hal_mem_read32(scratch + 4u);
    if (base == 0u) return 0u;
    variant = hal_mem_read8(scratch + 9u);
    base = hal_mem_read32(scratch + 4u);
    uint32_t offset = hal_mem_read16(base + variant * 2u);
    hal_mem_write16(scratch + 2u, (uint16_t)offset);
    if (offset == 0xFFFFu) {
        offset = hal_mem_read16(base);
        hal_mem_write16(scratch + 2u, (uint16_t)offset);
    }
    offset = hal_mem_read16(scratch + 2u);
    base = hal_mem_read32(scratch + 4u);
    return base + offset;
}

void uni_8c079176(uint32_t actor, uint32_t action, const UniSec4Calls *calls)
{
    uint32_t variant = hal_mem_read8(actor + 0xF7u);
    uint32_t selector = hal_mem_read16(actor + 0xEAu);
    uint32_t descriptor = hal_mem_read32(actor + 0xDCu);
    uint32_t table = calls != 0 && calls->action_scratch != 0u
        ? uni_8c0bcc3a(descriptor, selector, variant, calls->action_scratch)
        : uni_sec4_original_call(calls, 0x8C0BCC3Au, 3u, descriptor, selector, variant);
    hal_mem_write32(actor + 0x200u, 0u);
    hal_mem_write8(actor + 0x204u, 0u);
    /* Traza opcional de la carga de animación: con K' la entrada deja el puntero
     * a cero, y el registro dice si la tabla salió vacía o si la acción no cabe
     * en ella. */
    if (kofxi_anim_load_trace)
        kofxi_anim_load_trace(actor, action, table, descriptor, selector, variant);
    if (table == 0u) {
        hal_mem_write32(actor + 0x200u, 0u);
        hal_mem_write8(actor + 0x204u, 0u);
    } else if ((action & 0xFFFFu) < hal_mem_read16(table)) {
        uint32_t offset = hal_mem_read16(table + (action & 0xFFFFu) * 2u + 2u);
        hal_mem_write32(actor + 0x200u, table + offset);
        uint32_t stream = hal_mem_read32(actor + 0x200u);
        hal_mem_write8(actor + 0x204u, hal_mem_read8(stream));
    }
    hal_mem_write32(actor + 0x498u, hal_mem_read32(actor + 0x498u) | 0x80u);
}

/* 0x8C0A5E94: signed guest increments represented as modulo-32 additions. */
void uni_8c0a5e94(uint32_t side, uint32_t increment)
{
    if ((hal_mem_read8(0x8C27CB5Du) & 3u) == 3u) return;
    uint32_t address = 0x8C27CBE8u + side * 0x1F8u;
    hal_mem_write32(address, hal_mem_read32(address) + increment);
}

/* Metadata bank lookup; the caller below narrows the selector to a byte. */
uint32_t uni_8c0bc748(uint32_t selector)
{
    uint32_t row = hal_mem_read8(0x8C35B058u + (selector & 0xFFFFu));
    return hal_mem_read32(0x8C35B230u + row * 0x98u);
}

/* 0x8C0BC6D4 / 0x8C0BC714 / 0x8C0BC734: state globals, one word read each. */
uint32_t uni_8c0bc6d4(void)
{
    return hal_mem_read32(0x8C35BD38u);
}
uint32_t uni_8c0bc714(void)
{
    return hal_mem_read32(0x8C35BD48u);
}
uint32_t uni_8c0bc734(void)
{
    return hal_mem_read32(0x8C35BD50u);
}

uint32_t uni_8c0bd2ba(uint32_t selector, uint32_t entry)
{
    uint32_t base = uni_8c0bc748(selector & 255u);
    if (base == 0u) return 0u;
    /* Unlike the parameter bank, FFFF is an ordinary unsigned offset. */
    return base + hal_mem_read16(base + (entry & 255u) * 2u);
}

/* 0x8C0BD116: signed action metadata; first matching descriptor bank wins. */
uint32_t uni_8c0bd116(uint32_t descriptor, uint32_t selector,
    uint32_t variant, uint32_t action, uint32_t mode)
{
    mode &= 255u;
    if (mode > 1u) return 0u;
    uint32_t entry;
    int indexed;
    if ((descriptor & 0x8300u) != 0u) { entry = mode * 2u; indexed = 1; }
    else if ((descriptor & 0x600C00u) != 0u) { entry = mode * 2u + 1u; indexed = 0; }
    else return 0u;
    uint32_t base = uni_8c0bd2ba(selector, entry);
    if (base == 0u) return 0u;
    if (indexed) {
        uint32_t offset = hal_mem_read16(base + (variant & 255u) * 2u);
        if (offset == 0xFFFFu) offset = hal_mem_read16(base);
        base += offset;
    }
    uint32_t value = hal_mem_read8(base + (action & 0xFFFFu));
    return value >= 128u ? value | 0xFFFFFF00u : value;
}

uint32_t uni_8c0bcee8(uint32_t selector)
{
    uint32_t row = hal_mem_read8(0x8C35B058u + (selector & 0xFFFFu));
    return hal_mem_read32(0x8C35B21Cu + row * 0x98u);
}
uint32_t uni_8c0bcf20(uint32_t selector, uint32_t entry)
{
    /* This caller narrows selector to byte before invoking the word helper. */
    uint32_t base = uni_8c0bcee8(selector & 255u);
    if (base == 0u) return 0u;
    uint32_t offset = hal_mem_read16(base + (entry & 255u) * 2u);
    return offset == 0xFFFFu ? 0u : base + offset;
}

/* 0x8C0BCFEE: 18-byte parameter records, mixed unsigned/signed fields. */
uint32_t uni_8c0bcfee(uint32_t selector, uint32_t index, uint32_t field,
    const UniSec4Calls *calls)
{
    selector &= 0xFFFFu;
    if (selector >= 0x8000u) selector |= 0xFFFF0000u;
    (void)calls;
    uint32_t base = uni_8c0bcf20(selector, 0u);
    if (base == 0u) return 0u;
    uint32_t record = base + (index & 0xFFFFu) * 18u;
    field &= 255u;
    if (field >= 16u) return 0u;
    uint32_t value;
    if (field < 10u) value = hal_mem_read8(record + (field ^ 1u));
    else if (field < 14u) {
        value = hal_mem_read8(record + (field ^ 1u));
        if (value >= 128u) value |= 0xFFFFFF00u;
    } else {
        value = hal_mem_read16(record + (field == 14u ? 14u : 16u));
        if (value >= 0x8000u) value |= 0xFFFF0000u;
    }
    return value;
}

/* 0x8C06EDDC: effect action update. Action-table lookup remains an explicit native
 * bridge; incidental argument registers are not semantic parameters. */
static uint32_t uni_update_signed_word(uint32_t value)
{
    value &= 0xFFFFu;
    return value < 0x8000u ? value : value | 0xFFFF0000u;
}
static uint32_t uni_update_metadata(uint32_t actor, uint32_t mode)
{
    uint32_t action = uni_update_signed_word(hal_mem_read16(actor + 0xECu));
    uint32_t variant = hal_mem_read8(actor + 0xF7u);
    if (variant >= 128u) variant |= 0xFFFFFF00u;
    uint32_t selector = uni_update_signed_word(hal_mem_read16(actor + 0xEAu));
    uint32_t descriptor = hal_mem_read32(actor + 0xDCu);
    return uni_8c0bd116(descriptor, selector, variant, action, mode);
}
/* Shared ordered state mutations used by both final action updates and CPU adapters. */
uint32_t uni_action_refresh_byte(uint32_t actor)
{
    uint32_t value = hal_mem_read8(actor + 0x39Fu) | 0x3Fu;
    hal_mem_write8(actor + 0x39Fu, (uint8_t)value);
    return value;
}
uint32_t uni_action_retain_state_flags(uint32_t actor)
{
    uint32_t value = hal_mem_read32(actor + 0x270u) & 0x600u;
    hal_mem_write32(actor + 0x270u, value);
    return value;
}
uint32_t uni_action_mark_changed(uint32_t actor)
{
    uint32_t value = hal_mem_read32(actor + 0x498u) | 0x20u;
    hal_mem_write32(actor + 0x498u, value);
    return value;
}
uint32_t uni_action_clear_state_bit(uint32_t actor, uint32_t mask)
{
    uint32_t value = hal_mem_read32(actor + 0x490u) & ~mask;
    hal_mem_write32(actor + 0x490u, value);
    return value;
}

void uni_8c06eae4(uint32_t actor, const UniSec4Calls *calls)
{
    uint32_t action = hal_mem_read16(actor + 0xF0u);
    uint32_t parent = uni_8c0a3806(hal_mem_read32(actor + 0xDCu));
    uint32_t rival = uni_8c0a3836(hal_mem_read32(actor + 0xDCu));
    uint32_t variant = hal_mem_read8(actor + 0xF7u);
    if (variant >= 128u) variant |= 0xFFFFFF00u;
    uint32_t selector = uni_update_signed_word(hal_mem_read16(actor + 0xEAu));
    uint32_t descriptor = hal_mem_read32(actor + 0xDCu);
    uint32_t record = calls->action_scratch != 0u
        ? uni_8c0bc976(descriptor, selector, variant, calls->action_scratch)
        : uni_sec4_original_call(calls, 0x8C0BC976u, 3u, descriptor, selector, variant);
    if (action < hal_mem_read32(record)) {
        (void)hal_mem_read8(record + action * 4u + 4u);
        (void)hal_mem_read8(record + action * 4u + 5u);
    }
    (void)uni_action_refresh_byte(actor);
    (void)uni_action_retain_state_flags(actor);
    uni_8c095d36(actor);
    hal_mem_write16(actor + 0xEEu, hal_mem_read16(actor + 0xECu));
    hal_mem_write16(actor + 0xECu, (uint16_t)action);
    hal_mem_write16(actor + 0xF0u, 0xFFFFu);
    hal_mem_write16(actor + 0xF2u, 0xFFFFu);
    hal_mem_write16(actor + 0xF4u, 0xFFFFu);
    (void)uni_action_mark_changed(actor);
    uint32_t tag = uni_update_metadata(actor, 1u) & 255u;
    uint32_t delta = uni_8c0bcfee(uni_update_signed_word(hal_mem_read16(actor + 0xEAu)), tag, 10u, calls);
    hal_mem_write16(parent + 0x4DAu, (uint16_t)(hal_mem_read16(parent + 0x4DAu) + delta));
    delta = uni_8c0bcfee(uni_update_signed_word(hal_mem_read16(actor + 0xEAu)), tag, 12u, calls);
    hal_mem_write16(rival + 0x4DAu, (uint16_t)(hal_mem_read16(rival + 0x4DAu) + delta));
    uint32_t flags = uni_update_metadata(actor, 0u) & 255u;
    hal_mem_write32(actor + 0x49Cu, hal_mem_read32(actor + 0x49Cu) & 0xFFFFF3FFu);
    if ((flags & 1u) != 0u) hal_mem_write32(actor + 0x49Cu, hal_mem_read32(actor + 0x49Cu) | 0x400u);
    if ((flags & 2u) != 0u) hal_mem_write32(actor + 0x49Cu, hal_mem_read32(actor + 0x49Cu) | 0x800u);
    hal_mem_write8(actor + 0x4EAu, (uint8_t)(flags >> 5u));
    uint32_t state = hal_mem_read32(actor + 0x490u);
    hal_mem_write32(actor + 0x490u, (flags & 8u) != 0u ? state | 1u : state & 0xFFFFFFFEu);
    hal_mem_write32(actor + 0x490u, hal_mem_read32(actor + 0x490u) | 2u);
    if ((hal_mem_read32(actor + 0x4A0u) & 0x20u) != 0u)
        hal_mem_write8(actor + 0x3ECu, hal_mem_read8(parent + 0x3ECu));
    hal_mem_write32(actor + 0x4A0u, hal_mem_read32(actor + 0x4A0u) & 0xFFFFFFDFu);
    delta = uni_8c0bcfee(uni_update_signed_word(hal_mem_read16(parent + 0xEAu)), tag, 14u, calls);
    delta = uni_update_signed_word(delta) * 100u;
    uint32_t side = (hal_mem_read32(parent + 0xDCu) & 12u) >> 2u;
    uni_8c0a5e94(side, delta);
    uni_8c079176(actor, action, calls);
}

void uni_8c06eddc(uint32_t actor, const UniSec4Calls *calls)
{
    uint32_t action = hal_mem_read16(actor + 0xF0u);
    (void)uni_8c0a3806(hal_mem_read32(actor + 0xDCu));
    (void)uni_8c0a3836(hal_mem_read32(actor + 0xDCu));
    uint32_t variant = hal_mem_read8(actor + 0xF7u);
    variant = variant < 128u ? variant : variant | 0xFFFFFF00u;
    uint32_t selector = hal_mem_read16(actor + 0xEAu);
    selector = selector < 0x8000u ? selector : selector | 0xFFFF0000u;
    uint32_t descriptor = hal_mem_read32(actor + 0xDCu);
    uint32_t record = calls->action_scratch != 0u
        ? uni_8c0bc976(descriptor, selector, variant, calls->action_scratch)
        : uni_sec4_original_call(calls, 0x8C0BC976u, 3u, descriptor, selector, variant);
    if (action < hal_mem_read32(record)) {
        record += action * 4u + 4u;
        /* The first metadata byte is read even though its value is discarded. */
        (void)hal_mem_read8(record);
        (void)hal_mem_read8(record + 1u);
    }
    (void)uni_action_refresh_byte(actor);
    (void)uni_action_retain_state_flags(actor);
    uni_8c095d36(actor);
    hal_mem_write16(actor + 0xEEu, hal_mem_read16(actor + 0xECu));
    hal_mem_write16(actor + 0xECu, (uint16_t)action);
    hal_mem_write16(actor + 0xF0u, 0xFFFFu);
    hal_mem_write16(actor + 0xF2u, 0xFFFFu);
    hal_mem_write16(actor + 0xF4u, 0xFFFFu);
    (void)uni_action_mark_changed(actor);
    (void)uni_action_clear_state_bit(actor, 1u);
    (void)uni_action_clear_state_bit(actor, 2u);
    hal_mem_write8(actor + 0x3ECu, 0u);
}

/* Creation bodies 0x8C0967F0/0x8C096AB0. Parent queries are recovered C.
 * Allocators and final updates use recovered C when a lookup frame is supplied.
 * The shared float-return helper is recovered above (single precision). */
static uint32_t uni_sign_extend_word(uint32_t value);
static uint32_t uni_sign_extend_byte(uint32_t value)
{
    value &= 255u;
    return value < 128u ? value : value | 0xFFFFFF00u;
}
static void uni_creation_orientation(uint32_t actor, uint32_t source, uint32_t type)
{
    type &= 0xFFFFu;
    if (type > 5u) return;
    uint32_t value;
    if (type <= 1u) {
        if ((hal_mem_read32(source + 0xDCu) & 0x300u) != 0u)
            value = type == 0u ? 1u : 0x82u;
        else {
            value = hal_mem_read8(source + 8u);
            if (type == 1u) value |= 0x80u;
        }
    } else value = type + 1u;
    hal_mem_write8(actor + 8u, (uint8_t)value);
    /* Native reads the just-written byte before the descriptor. */
    uint32_t selector = uni_sign_extend_byte(hal_mem_read8(actor + 8u));
    uint32_t descriptor = hal_mem_read32(actor + 0xDCu);
    float result = uni_8c08d170(descriptor, selector);
    uint32_t bits;
    memcpy(&bits, &result, sizeof bits);
    hal_mem_write32(actor + 4u, bits);
}
static uint32_t uni_creation_body(const uint32_t *args, const UniSec4Calls *calls,
    unsigned a003)
{
    uint32_t source = args[a003 ? 6u : 5u];
    uint32_t parent, flags;
    if ((hal_mem_read32(source + 0xDCu) & 0x01E08000u) != 0u) {
        uint32_t selector = uni_sign_extend_byte(hal_mem_read8(source + 0x5F1u));
        uint32_t descriptor = hal_mem_read32(source + 0xDCu);
        parent = uni_8c0d0c60(descriptor, selector);
        flags = a003 ? ((args[1] & 0xFFFFu) ? 0x400000u : 0x200000u)
                     : ((args[1] & 0xFFFFu) ? 0x1000000u : 0x800000u);
    } else {
        uint32_t descriptor = hal_mem_read32(source + 0xDCu);
        parent = uni_descriptor_fighter_context(descriptor);
        flags = a003 ? ((args[1] & 0xFFFFu) ? 0x800u : 0x400u)
                     : ((args[1] & 0xFFFFu) ? 0x2000u : 0x1000u);
    }
    uint32_t allocation[7] = {parent, flags};
    unsigned n = 2u;
    if (a003) allocation[n++] = 0x8C095AA0u;
    allocation[n++] = 0x8C096074u;
    allocation[n++] = uni_sign_extend_word(args[3]);
    allocation[n++] = uni_sign_extend_word(args[4]);
    allocation[n++] = source;
    uint32_t created = a003 ? uni_8c0b13fc(allocation, calls)
                            : uni_8c0b16d4(allocation, calls);
    (void)n;
    if (created == 0u) return 0u;
    uint32_t actor = hal_mem_read32(created + 16u);
    hal_mem_write16(actor + 0xF0u, (uint16_t)args[0]);
    hal_mem_write32(actor + 0x3F0u, uni_sign_extend_word(args[3]));
    hal_mem_write32(actor + 0x3F4u, uni_sign_extend_word(args[4]));
    if (a003) hal_mem_write8(actor + 0x5F0u, (uint8_t)args[5]);
    uni_creation_orientation(actor, source, args[2]);
    if (a003) {
        uint32_t state = hal_mem_read32(actor + 0x4A0u);
        hal_mem_write32(actor + 0x4A0u, state | 32u);
        if (calls->action_scratch != 0u) uni_8c06eae4(actor, calls);
        else (void)uni_sec4_original_call(calls, 0x8C06EAE4u, 1u, actor, 0u, 0u);
        hal_mem_write8(actor + 0x3E8u, 0u);
        uint32_t parent_actor = hal_mem_read32(parent + 16u);
        hal_mem_write8(actor + 0x3E9u, hal_mem_read8(parent_actor + 0x3E8u));
    } else if (calls->action_scratch != 0u) uni_8c06eddc(actor, calls);
    else (void)uni_sec4_original_call(calls, 0x8C06EDDCu, 1u, actor, 0u, 0u);
    return 1u;
}
uint32_t uni_8c0967f0(const uint32_t arguments[6], const UniSec4Calls *calls)
{
    return uni_creation_body(arguments, calls, 0u);
}
uint32_t uni_8c096ab0(const uint32_t arguments[7], const UniSec4Calls *calls)
{
    return uni_creation_body(arguments, calls, 1u);
}

/* A002/A003 callers use C creation when an explicit lookup frame is supplied.
 * Without that frame, invoke_many preserves the native handoff. */
static uint32_t uni_sign_extend_word(uint32_t value);
static uint32_t uni_script_creation(uint32_t operands, uint32_t object,
    const UniSec4Calls *calls, unsigned words, uint32_t target)
{
    if ((hal_mem_read8(object + 0x438u) & 2u) != 0u) {
        uint32_t args[7];
        for (unsigned i = 0; i < 3u; ++i)
            args[i] = uni_sign_extend_word(hal_mem_read16(operands + i * 2u));
        for (unsigned i = 3; i < 5u; ++i) {
            const uint16_t value = hal_mem_read16(operands + i * 2u);
            const uint32_t bits = hal_mem_read32(object + 0x90u + (i - 3u) * 4u);
            float factor;
            memcpy(&factor, &bits, sizeof factor);
            volatile float product = (float)value * factor;
            args[i] = uni_sign_extend_word(uni_ftrc(product));
        }
        if (words == 6u) {
            args[5] = uni_sign_extend_word(hal_mem_read16(operands + 10u));
            args[6] = object;
        } else {
            args[5] = object;
        }
        if (calls->action_scratch != 0u) {
            if (target == 0x8C0967F0u) (void)uni_8c0967f0(args, calls);
            else (void)uni_8c096ab0(args, calls);
        } else (void)calls->invoke_many(calls->context, target, words + 1u, args);
    }
    return words;
}

uint32_t uni_script_a002(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls)
{
    (void)context;
    return uni_script_creation(operands, object, calls, 5u, 0x8C0967F0u);
}

uint32_t uni_script_a003(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls)
{
    (void)context;
    return uni_script_creation(operands, object, calls, 6u, 0x8C096AB0u);
}

/* 0x8C08D738. Accept the single-bit mode tags used by the deferred queue. */
uint32_t uni_8c08d738(uint32_t mode)
{
    const uint32_t tag = mode & 0xFFFFFF00u;
    switch (tag) {
    case 0x00000100u: case 0x00000200u: case 0x00000400u: case 0x00000800u:
    case 0x00001000u: case 0x00002000u: case 0x00004000u: case 0x00008000u:
    case 0x00010000u: case 0x00020000u: case 0x00040000u: case 0x00080000u:
    case 0x00100000u: case 0x00200000u: case 0x00400000u: case 0x00800000u:
    case 0x01000000u:
        return 0u;
    default:
        return 1u;
    }
}

/* 0x8C08D898. Queue an object under its mode tag; malformed tags and a full
 * queue enter the original non-returning panic routine. */
uint32_t uni_8c08d898(uint32_t object, const UniSec4Calls *calls)
{
    const uint32_t count_address = 0x8C217FCCu;
    uint32_t count, mode;
    if (object == 0u) {
        (void)uni_sec4_original_call(calls, 0x8C0950EEu, 0u, 0u, 0u, 0u);
        return 0u;
    }
    count = hal_mem_read32(count_address);
    if (count >= 0x80u) {
        (void)uni_sec4_original_call(calls, 0x8C0950EEu, 0u, 0u, 0u, 0u);
        return 0u;
    }
    mode = hal_mem_read32(object + 0xDCu);
    if (uni_8c08d738(mode) != 0u) {
        (void)uni_sec4_original_call(calls, 0x8C0950EEu, 0u, 0u, 0u, 0u);
        return 0u;
    }
    count = hal_mem_read32(count_address);
    hal_mem_write32(0x8C217FD0u + count * 4u, object);
    count = hal_mem_read32(count_address);
    hal_mem_write32(count_address, count + 1u);
    return 0x8C217FD0u;
}

/* 0x8C0991BE. The handler body is lifted; callees without C remain explicit
 * original-SH4 calls through UniSec4Calls so the comparator never stubs them. */
uint32_t uni_script_a029(uint32_t operands, uint32_t object, uint32_t context,
    const UniSec4Calls *calls)
{
    uint32_t resolved, word, flags, delta;
    uint16_t first, second, source_x, base_x;
    uint8_t position;
    (void)operands;
    if ((hal_mem_read32(object + 0xDCu) & 0x01402800u) != 0u) {
        resolved = uni_interp_resolve_slot(object);
        if ((hal_mem_read32(resolved + 0x494u) & 0x08000000u) == 0u) {
            word = hal_mem_read32(object + 0x270u);
            hal_mem_write32(object + 0x270u, word & 0xFFFE7FFFu);
        } else {
            word = hal_mem_read32(object + 0x270u);
            hal_mem_write32(object + 0x270u, word | 0x00018000u);
        }
    }
    (void)uni_sec4_original_call(calls, 0x8C082616u, 2u, object, context, 0u);
    base_x = hal_mem_read16(object + 0x434u);
    source_x = hal_mem_read16(object);
    delta = (uint32_t)source_x - base_x;
    first = hal_mem_read16(object + 0x436u);
    second = hal_mem_read16(object + 2u);
    word = hal_mem_read16(object + 0x430u);
    hal_mem_write16(object + 0x430u, (uint16_t)(word + delta));
    delta = (uint32_t)second - first;
    word = hal_mem_read16(object + 0x432u);
    hal_mem_write16(object + 0x432u, (uint16_t)(word + delta));
    position = hal_mem_read8(object + 0x8Cu);
    (void)uni_sec4_original_call(calls, 0x8C0844FCu, 3u, object,
        object + 0x268u, (position & 0x80u) ? (uint32_t)position | 0xFFFFFF00u : position);
    (void)uni_8c084a34(object + 0x5F8u);
    if ((hal_mem_read32(object + 0xDCu) & 0x01E03C00u) == 0u) {
        hal_mem_write16(object + 0x43Au, 0u);
    } else {
        flags = uni_8c0965a4(object);
        hal_mem_write16(object + 0x43Au, (uint16_t)flags);
    }
    word = hal_mem_read16(object + 0x42Eu);
    hal_mem_write16(object + 0x42Eu, (uint16_t)(word & 0x0FFFu));
    word = hal_mem_read16(object + 0x42Eu);
    flags = hal_mem_read16(object + 0x43Au);
    if ((flags & (uint16_t)~word) != 0u)
        return hal_mem_read16(object + 0xF2u) == 0xFFFFu ? 0x20u : 0u;
    (void)uni_8c0965a4(object);
    (void)uni_a029_0824b8(calls);
    (void)uni_sec4_original_call(calls, 0x8C08258Cu, 1u, object, 0u, 0u);
    (void)uni_8c08d898(object, calls);
    (void)uni_sec4_original_call(calls, 0x8C076808u, 1u, object, 0u, 0u);
    (void)uni_a029_0b1804(object);
    (void)uni_sec4_original_call(calls, 0x8C078F80u, 1u, object, 0u, 0u);
    (void)uni_a029_079230(object);
    return 0u;
}

/* 0x8C084A34. The pointed record begins with a 16-bit countdown and signed
 * words at +2/+4. A nonzero odd countdown copies the pair (sign-extended to
 * words) to +8/+12; all other paths clear that pair. The countdown is then
 * decremented once. On zero, SH-4 leaves r0 untouched; its caller ignores that
 * return, so C returns zero and the verifier marks that result undefined. */
uint32_t uni_8c084a34(uint32_t record)
{
    uint32_t countdown = hal_mem_read16(record);
    uint32_t selector, value, result = 0u;
    if (countdown == 0u) {
        hal_mem_write32(record + 8u, 0u);
        hal_mem_write32(record + 12u, 0u);
        return 0u;
    }
    selector = hal_mem_read16(record);
    if ((selector & 1u) != 0u) {
        value = hal_mem_read16(record + 2u);
        hal_mem_write32(record + 8u, value & 0x8000u ? value | 0xFFFF0000u : value);
        value = hal_mem_read16(record + 4u);
        hal_mem_write32(record + 12u, value & 0x8000u ? value | 0xFFFF0000u : value);
        result = value & 0x8000u ? value | 0xFFFF0000u : value;
    } else {
        hal_mem_write32(record + 8u, 0u);
        hal_mem_write32(record + 12u, 0u);
    }
    countdown = hal_mem_read16(record);
    hal_mem_write16(record, (uint16_t)(countdown - 1u));
    return result;
}

static uint32_t uni_sign_extend_word(uint32_t value)
{
    value &= 0xFFFFu;
    return (value & 0x8000u) != 0u ? value | 0xFFFF0000u : value;
}

static int uni_signed_less(uint32_t left, uint32_t right)
{
    const int left_negative = (left & 0x80000000u) != 0u;
    const int right_negative = (right & 0x80000000u) != 0u;
    if (left_negative != right_negative) return left_negative;
    return left < right;
}

/* 0x8C0966B2. Return mask bits for signed positions outside four live bounds.
 * The repeated reads are observable and match the original SH-4 ordering. */
uint32_t uni_8c0966b2(uint32_t pair)
{
    uint32_t result = 0u;
    uint32_t value = uni_sign_extend_word(hal_mem_read16(pair + 2u));
    uint32_t bound = uni_sign_extend_word(hal_mem_read16(0x8C2179AEu));
    if (uni_signed_less(value, bound)) result |= 0x10u;
    value = uni_sign_extend_word(hal_mem_read16(pair + 2u));
    bound = uni_sign_extend_word(hal_mem_read16(0x8C2179B0u));
    if (uni_signed_less(bound, value)) result |= 0x20u;
    value = uni_sign_extend_word(hal_mem_read16(pair));
    bound = uni_sign_extend_word(hal_mem_read16(0x8C2179B2u));
    if (uni_signed_less(value, bound)) result |= 0x40u;
    value = uni_sign_extend_word(hal_mem_read16(pair));
    bound = uni_sign_extend_word(hal_mem_read16(0x8C2179B4u));
    if (uni_signed_less(bound, value)) result |= 0x80u;
    return result;
}

/* 0x8C096722. Companion lower mask uses a second set of signed limits. */
uint32_t uni_8c096722(uint32_t pair)
{
    uint32_t result = 0u;
    uint32_t value = uni_sign_extend_word(hal_mem_read16(pair + 2u));
    uint32_t bound = uni_sign_extend_word(hal_mem_read16(0x8C27CAB4u));
    if (uni_signed_less(value, bound)) result |= 1u;
    value = uni_sign_extend_word(hal_mem_read16(pair + 2u));
    bound = uni_sign_extend_word(hal_mem_read16(0x8C27CAB6u));
    if (uni_signed_less(bound, value)) result |= 2u;
    value = uni_sign_extend_word(hal_mem_read16(pair));
    bound = uni_sign_extend_word(hal_mem_read16(0x8C27CAB8u));
    if (uni_signed_less(value, bound)) result |= 4u;
    value = uni_sign_extend_word(hal_mem_read16(pair));
    bound = uni_sign_extend_word(hal_mem_read16(0x8C27CABAu));
    if (uni_signed_less(bound, value)) result |= 8u;
    return result;
}

/* 0x8C09660A. Compare the pair against adjusted live bounds and return the
 * four high mask bits. Global margins are unsigned when added/subtracted. */
uint32_t uni_8c09660a(uint32_t pair)
{
    uint32_t result = 0u;
    uint32_t value = uni_sign_extend_word(hal_mem_read16(pair + 2u));
    uint32_t bound = uni_sign_extend_word(hal_mem_read16(0x8C2179AEu));
    uint32_t margin = hal_mem_read16(0x8C2179A4u);
    bound -= margin;
    if (uni_signed_less(value, bound)) result |= 0x1000u;
    value = uni_sign_extend_word(hal_mem_read16(pair + 2u));
    bound = uni_sign_extend_word(hal_mem_read16(0x8C2179B0u));
    margin = hal_mem_read16(0x8C2179A4u);
    bound += margin;
    if (uni_signed_less(bound, value)) result |= 0x2000u;
    value = uni_sign_extend_word(hal_mem_read16(pair));
    bound = uni_sign_extend_word(hal_mem_read16(0x8C2179B2u));
    margin = hal_mem_read16(0x8C2179A2u);
    bound -= margin;
    if (uni_signed_less(value, bound)) result |= 0x4000u;
    value = uni_sign_extend_word(hal_mem_read16(pair));
    bound = uni_sign_extend_word(hal_mem_read16(0x8C2179B4u));
    margin = hal_mem_read16(0x8C2179A2u);
    bound += margin;
    if (uni_signed_less(bound, value)) result |= 0x8000u;
    return uni_sign_extend_word(result);
}

/* 0x8C0965A4. Combine three limit masks, update object+0x438's two flags
 * when their respective mask groups are empty, and return signed mask bits. */
uint32_t uni_8c0965a4(uint32_t pair)
{
    uint32_t flags = uni_8c0966b2(pair);
    uint32_t additional = uni_8c096722(pair);
    uint8_t state;
    flags |= additional;
    additional = uni_8c09660a(pair);
    flags |= additional;
    if ((flags & 0x00F0u) == 0u) {
        state = hal_mem_read8(pair + 0x438u);
        hal_mem_write8(pair + 0x438u, (uint8_t)(state | 8u));
    }
    if ((flags & 0x000Fu) == 0u) {
        state = hal_mem_read8(pair + 0x438u);
        hal_mem_write8(pair + 0x438u, (uint8_t)(state | 0x10u));
    }
    return uni_sign_extend_word(flags);
}

/* Sec10 record handlers, dispatched from 0x8C083328 through the 26-entry table
 * at 0x8C12A850 (two copies of one 13-handler block). Shared ABI:
 * r4=cursor into the Sec10 stream, r5=record, r6=mode; r0 = bytes consumed,
 * which the caller adds to the cursor. See
 * docs/research/animation/sec10-record-handlers-2026-10-04.md.
 * These three consume nothing and only act when the mode byte is exactly 1.
 */

/* 0x8C084E7C. Table slots 0x00 and 0x0D. Spills its three arguments and
 * returns; it touches no guest memory at all, in any mode.
 */
uint32_t uni_sec10_record_nop(uint32_t cursor, uint32_t record, uint32_t mode)
{
    (void)cursor; (void)record; (void)mode;
    return 0u;
}

/* 0x8C084E96. Table slots 0x01 and 0x0E. Type tag 0 with blank defaults.
 * Write order is not field order: word 14 is stored before words 6..12.
 * 0xFF comes from the pool word 0x00FF at 0x8C084EEE.
 */
uint32_t uni_sec10_record_type0_w0(uint32_t cursor, uint32_t record, uint32_t mode)
{
    (void)cursor;
    if ((mode & 0xFFu) == 1u) {
        hal_mem_write8(record + 1u, 0x00u);
        hal_mem_write8(record + 2u, 0xFFu);
        hal_mem_write8(record + 3u, 0xFFu);
        hal_mem_write8(record + 4u, 0xFFu);
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, 0u);
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
    }
    return 0u;
}

/* 0x8C084FA4. Table slots 0x04 and 0x11. Type tag 3 with fixed constants.
 * Same out-of-order word 14 store as the type 0 handler. Pool words:
 * 0x00C0 at 0x8C084FFC and 0xF600 at 0x8C084FFE. The original loads the
 * latter with mov.w, which sign-extends to 0xFFFFF600 in r0; the mov.w store
 * keeps the low half, so the recorded value is 0xF600.
 */
uint32_t uni_sec10_record_type3_w0(uint32_t cursor, uint32_t record, uint32_t mode)
{
    (void)cursor;
    if ((mode & 0xFFu) == 1u) {
        hal_mem_write8(record + 1u, 0x03u);
        hal_mem_write8(record + 2u, 0x40u);
        hal_mem_write8(record + 3u, 0xC0u);
        hal_mem_write8(record + 4u, 0xC0u);
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, 0xF600u);
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
    }
    return 0u;
}

/* Type 1 ladder: same record, growing operand width. Each handler reads its
 * words from the stream in order, and each word field is an 8-bit value placed
 * at a shifted position and then sign-extended from its own top bit. The
 * sign-extension step re-reads the field it just stored, so the read appears
 * twice when the branch is taken; that order is part of the contract.
 */

/* 0x8C084EF0. Table slots 0x02 and 0x0F. Type 1, no operands.
 * 0xFF is the pool word 0x00FF at 0x8C084F48.
 */
uint32_t uni_sec10_record_type1_w0(uint32_t cursor, uint32_t record, uint32_t mode)
{
    (void)cursor;
    if ((mode & 0xFFu) == 1u) {
        hal_mem_write8(record + 1u, 0x01u);
        hal_mem_write8(record + 2u, 0x01u);
        hal_mem_write8(record + 3u, 0x01u);
        hal_mem_write8(record + 4u, 0xFFu);
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, 0u);
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
    }
    return 0u;
}

/* 0x8C085000. Table slots 0x05 and 0x12. Type 1, one operand word split into
 * the two bytes at +2 and +3. The original loads the word with mov.w, which
 * sign-extends, but every use goes through extu.w first, so the halves are
 * unsigned.
 */
uint32_t uni_sec10_record_type1_w2(uint32_t cursor, uint32_t record, uint32_t mode)
{
    if ((mode & 0xFFu) == 1u) {
        const uint32_t a = hal_mem_read16(cursor);
        hal_mem_write8(record + 1u, 0x01u);
        hal_mem_write8(record + 2u, (uint8_t)(a >> 8));
        hal_mem_write8(record + 3u, (uint8_t)a);
        hal_mem_write8(record + 4u, 0xFFu);
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, 0u);
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
    }
    return 2u;
}

/* Store a shifted 8-bit field, then sign-extend it from `sign` by re-reading
 * what was just stored, exactly as the original does. */
static void uni_sec10_store_field(uint32_t field, uint32_t value, uint32_t mask,
                                  uint32_t sign, uint32_t extend)
{
    hal_mem_write16(field, 0u);
    hal_mem_write16(field, (uint16_t)(value & mask));
    if ((hal_mem_read16(field) & sign) != 0u) {
        hal_mem_write16(field, (uint16_t)(hal_mem_read16(field) | extend));
    }
}

/* 0x8C085160. Table slots 0x08 and 0x15. Type 1, two operand words: the first
 * splits into the bytes, the second carries two 8-bit fields at +6 and +8.
 */
uint32_t uni_sec10_record_type1_w4(uint32_t cursor, uint32_t record, uint32_t mode)
{
    if ((mode & 0xFFu) == 1u) {
        const uint32_t a = hal_mem_read16(cursor);
        hal_mem_write8(record + 1u, 0x01u);
        hal_mem_write8(record + 2u, (uint8_t)(a >> 8));
        hal_mem_write8(record + 3u, (uint8_t)a);
        hal_mem_write8(record + 4u, 0xFFu);
        hal_mem_write16(record + 14u, 0u);
        const uint32_t b = hal_mem_read16(cursor + 2u);
        uni_sec10_store_field(record + 6u, b >> 5, 0x7F80u, 0x0400u, 0xFC00u);
        uni_sec10_store_field(record + 8u, b << 3, 0x7F80u, 0x0400u, 0xFC00u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
    }
    return 4u;
}

/* 0x8C0852A2. Table slots 0x0A and 0x17. Type 1, three operand words. The
 * third word uses a narrower field than the second: mask 0x3FC0 with sign bit
 * 0x200 and extension 0xFE00, against 0x7F80 / 0x400 / 0xFC00.
 */
uint32_t uni_sec10_record_type1_w6(uint32_t cursor, uint32_t record, uint32_t mode)
{
    if ((mode & 0xFFu) == 1u) {
        const uint32_t a = hal_mem_read16(cursor);
        hal_mem_write8(record + 1u, 0x01u);
        hal_mem_write8(record + 2u, (uint8_t)(a >> 8));
        hal_mem_write8(record + 3u, (uint8_t)a);
        hal_mem_write8(record + 4u, 0xFFu);
        hal_mem_write16(record + 14u, 0u);
        const uint32_t b = hal_mem_read16(cursor + 2u);
        uni_sec10_store_field(record + 6u, b >> 5, 0x7F80u, 0x0400u, 0xFC00u);
        uni_sec10_store_field(record + 8u, b << 3, 0x7F80u, 0x0400u, 0xFC00u);
        const uint32_t c = hal_mem_read16(cursor + 4u);
        uni_sec10_store_field(record + 10u, c >> 6, 0x3FC0u, 0x0200u, 0xFE00u);
        uni_sec10_store_field(record + 12u, c << 2, 0x3FC0u, 0x0200u, 0xFE00u);
    }
    return 6u;
}

/* Type 2 stores its operand words straight into the record, unmasked and with
 * no sign extension -- the opposite of the type 1 ladder. All of type 2 with
 * operands puts the LOW byte of the first word into both +2 and +3, then
 * re-reads +3 out of the record to fill +4.
 */

/* 0x8C084F4A. Table slots 0x03 and 0x10. Type 2, no operands.
 * 0x80 is the pool word 0x0080 at 0x8C084FA2.
 */
uint32_t uni_sec10_record_type2_w0(uint32_t cursor, uint32_t record, uint32_t mode)
{
    (void)cursor;
    if ((mode & 0xFFu) == 1u) {
        hal_mem_write8(record + 1u, 0x02u);
        hal_mem_write8(record + 2u, 0x80u);
        hal_mem_write8(record + 3u, 0x80u);
        hal_mem_write8(record + 4u, 0x80u);
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, 0u);
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
    }
    return 0u;
}

/* Bytes +2/+3/+4 as the type 2 operand handlers write them: the low half of the
 * first word twice, then +4 copied back out of +3. */
static void uni_sec10_record_type2_bytes(uint32_t record, uint32_t word)
{
    hal_mem_write8(record + 1u, 0x02u);
    hal_mem_write8(record + 2u, (uint8_t)word);
    hal_mem_write8(record + 3u, (uint8_t)word);
    hal_mem_write8(record + 4u, hal_mem_read8(record + 3u));
}

/* 0x8C08506C. Table slots 0x06 and 0x13. Type 2, one operand word.
 * The only handler of the thirteen that never touches word 14.
 */
uint32_t uni_sec10_record_type2_w2(uint32_t cursor, uint32_t record, uint32_t mode)
{
    if ((mode & 0xFFu) == 1u) {
        uni_sec10_record_type2_bytes(record, hal_mem_read16(cursor));
        hal_mem_write16(record + 6u, 0u);
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
    }
    return 2u;
}

/* 0x8C085234. Table slots 0x09 and 0x16. Type 2, two operand words; the second
 * lands in word 6 verbatim.
 */
uint32_t uni_sec10_record_type2_w4(uint32_t cursor, uint32_t record, uint32_t mode)
{
    if ((mode & 0xFFu) == 1u) {
        uni_sec10_record_type2_bytes(record, hal_mem_read16(cursor));
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, (uint16_t)hal_mem_read16(cursor + 2u));
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
    }
    return 4u;
}

/* 0x8C0853D6. Table slots 0x0B and 0x18. Type 2, three operand words, the
 * second and third stored verbatim into words 6 and 10.
 */
uint32_t uni_sec10_record_type2_w6(uint32_t cursor, uint32_t record, uint32_t mode)
{
    if ((mode & 0xFFu) == 1u) {
        uni_sec10_record_type2_bytes(record, hal_mem_read16(cursor));
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, (uint16_t)hal_mem_read16(cursor + 2u));
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, (uint16_t)hal_mem_read16(cursor + 4u));
        hal_mem_write16(record + 12u, 0u);
    }
    return 6u;
}

/* Byte +4 as the type 3 operand handlers choose it: cmp/pz on the
 * sign-extended word 6 selects which of +2 and +3 to copy. */
static void uni_sec10_record_type3_limit(uint32_t record)
{
    const uint32_t source = (hal_mem_read16(record + 6u) & 0x8000u) == 0u ? 2u : 3u;
    hal_mem_write8(record + 4u, hal_mem_read8(record + source));
}

/* 0x8C0850D0. Table slots 0x07 and 0x14. Type 3, two operand words. Unlike
 * every other handler here, both words are read before the record is touched.
 */
uint32_t uni_sec10_record_type3_w4(uint32_t cursor, uint32_t record, uint32_t mode)
{
    if ((mode & 0xFFu) == 1u) {
        const uint32_t a = hal_mem_read16(cursor);
        const uint32_t b = hal_mem_read16(cursor + 2u);
        hal_mem_write8(record + 1u, 0x03u);
        hal_mem_write8(record + 2u, (uint8_t)(a >> 8));
        hal_mem_write8(record + 3u, (uint8_t)a);
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, (uint16_t)b);
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, 0u);
        hal_mem_write16(record + 12u, 0u);
        uni_sec10_record_type3_limit(record);
    }
    return 4u;
}

/* 0x8C08544C. Table slots 0x0C and 0x19. Type 3, three operand words, read
 * interleaved with the stores rather than up front as in the two-word case.
 */
uint32_t uni_sec10_record_type3_w6(uint32_t cursor, uint32_t record, uint32_t mode)
{
    if ((mode & 0xFFu) == 1u) {
        const uint32_t a = hal_mem_read16(cursor);
        hal_mem_write8(record + 1u, 0x03u);
        hal_mem_write8(record + 2u, (uint8_t)(a >> 8));
        hal_mem_write8(record + 3u, (uint8_t)a);
        hal_mem_write16(record + 14u, 0u);
        hal_mem_write16(record + 6u, (uint16_t)hal_mem_read16(cursor + 2u));
        hal_mem_write16(record + 8u, 0u);
        hal_mem_write16(record + 10u, (uint16_t)hal_mem_read16(cursor + 4u));
        hal_mem_write16(record + 12u, 0u);
        uni_sec10_record_type3_limit(record);
    }
    return 6u;
}

/* 0x8C095FD6. Leaf, called only from uni_script_a028. Moves the pending script
 * pointer from object+0x3FC to object+0x3F8, clears bit 2 of the object flag
 * byte at 0x438 and sets bit 1, then zeroes the halfword at object+0x404.
 * Reads 0x438 twice: once per read-modify-write, as the original does.
 * Returns 0x404 because that pool constant is still in r0 at the rts; it is a
 * leftover, not a result, and uni_script_a028 overwrites r0 afterwards.
 */
uint32_t uni_object_commit_script_slot(uint32_t object)
{
    hal_mem_write32(object + 0x3F8u, hal_mem_read32(object + 0x3FCu));
    hal_mem_write8(object + 0x438u, (uint8_t)(hal_mem_read8(object + 0x438u) & 0xFBu));
    hal_mem_write8(object + 0x438u, (uint8_t)(hal_mem_read8(object + 0x438u) | 0x02u));
    hal_mem_write16(object + 0x404u, 0u);
    return 0x404u;
}

/* 0x8C099166. Slot 0x28 of the Sec4 A0xx table at 0x8C12B0B0, whose index is
 * the low byte of the opcode (slot 0x01 is uni_script_a001, which anchors the
 * scheme). A028 stores the operand pointer at object+0x3FC, then branches on
 * bit 2 of the object flag byte at 0x438: set commits the slot through
 * 0x8C095FD6, clear instead clears bit 1 of that byte -- the exact bit
 * uni_script_a001 gates on. So the two paths arm and disarm A001.
 *
 * Returns 16. That is NOT an operand count: the Sec4 census gives A028 arity 0
 * and the script words carry no operand for it. The low nibble is the word advance; the high
 * nibble selects the interpreter control path (see the Sec4 analysis).
 */
uint32_t uni_script_a028(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    hal_mem_write32(object + 0x3FCu, operands);
    if ((hal_mem_read8(object + 0x438u) & 4u) != 0u) {
        (void)uni_object_commit_script_slot(object);
    } else {
        hal_mem_write8(object + 0x438u, (uint8_t)(hal_mem_read8(object + 0x438u) & 0xFDu));
    }
    return 16u;
}

/* 0x8C09B6FC | uni_script_a05c | verified
 * On object+0x438 bit 2, saves the operand pointer at object+0x3F8, clears bit 2 and sets
 * bit 1. Otherwise it only clears bit 1. Keep the original read-modify-write
 * reads separate because they are part of the observable access sequence.
 */
uint32_t uni_script_a05c(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    if ((hal_mem_read8(object + 0x438u) & 4u) != 0u) {
        hal_mem_write32(object + 0x3F8u, operands);
        hal_mem_write8(object + 0x438u, (uint8_t)(hal_mem_read8(object + 0x438u) & 0xFBu));
        hal_mem_write8(object + 0x438u, (uint8_t)(hal_mem_read8(object + 0x438u) | 2u));
    } else {
        hal_mem_write8(object + 0x438u, (uint8_t)(hal_mem_read8(object + 0x438u) & 0xFDu));
    }
    return 16u;
}

/* 0x8C0B1370. Leaf, called from the Sec4 interpreter at 0x8C096152. Places the
 * destination's origin from the source's, offset by the destination's own
 * 0x5EC/0x5EE pair, with each offset negated unless its bit is set in the
 * source flag byte at 0x8C: bit 1 governs the first axis, bit 0 the second.
 * Then clears the two longs at +72 and +76. Writes nothing if either pointer
 * is null.
 *
 * The flag byte is read once per axis, not cached, and the source coordinate
 * of each axis is read just before that axis is stored -- the sequence is part
 * of the contract, so the temporaries here are not cosmetic.
 *
 * r0 at the rts is 76, the last immediate loaded into it, and on the early
 * exits it is simply whatever the caller left there. Neither is a designed
 * result. Both direct callers (0x8C0B13FC and
 * 0x8C0B16D4) discard r0, so the null-guard cases compare accesses/state but
 * classify the return as undefined.
 */
uint32_t uni_place_object_from_source(uint32_t destination, uint32_t source)
{
    if (destination == 0u) return 0u;
    if (source == 0u) return 0u;

    const uint32_t flags_first = hal_mem_read8(source + 0x8Cu);
    int32_t offset_first = (int32_t)(int16_t)hal_mem_read16(destination + 0x5ECu);
    if ((flags_first & 2u) == 0u) offset_first = -offset_first;

    const uint32_t flags_second = hal_mem_read8(source + 0x8Cu);
    int32_t offset_second = (int32_t)(int16_t)hal_mem_read16(destination + 0x5EEu);
    if ((flags_second & 1u) == 0u) offset_second = -offset_second;

    const int32_t source_first = (int32_t)(int16_t)hal_mem_read16(source + 0u);
    hal_mem_write16(destination + 0u, (uint16_t)(offset_first + source_first));
    const int32_t source_second = (int32_t)(int16_t)hal_mem_read16(source + 2u);
    hal_mem_write16(destination + 2u, (uint16_t)(offset_second + source_second));

    hal_mem_write32(destination + 72u, 0u);
    hal_mem_write32(destination + 76u, 0u);
    return 76u;
}

/* 0x8C096792. Called from the Sec4 interpreter at 0x8C096564. Picks one of two
 * resolvers on the mode bits 0x01E00000 of object+0xDC. The set path passes
 * that same word plus the sign-extended byte at object+0x5F1 and then returns
 * the long at +16 of whatever came back; the clear path passes the word alone
 * and returns the callee's result directly.
 *
 * object+0xDC is read twice, once for the test and once as the argument, and
 * object+0x5F1 is read between them. Both callees have verified C bodies; the
 * alternate branch remains outside the observed runtime mode domain.
 */
uint32_t uni_interp_resolve_slot(uint32_t object)
{
    const uint32_t mode = hal_mem_read32(object + 0xDCu);
    if ((mode & 0x01E00000u) != 0u) {
        const uint32_t selector = (uint32_t)(int32_t)(int8_t)hal_mem_read8(object + 0x5F1u);
        const uint32_t argument = hal_mem_read32(object + 0xDCu);
        const uint32_t resolved = uni_8c0d0c60(argument, selector);
        /* 28 del cuerpo mas los 21 de 0x8C0D0C60. */
        uni_interp_resolve_slot_cycles = 49u;
        return uni_sdram_read32_or_zero(resolved + 16u);
    }
    const uint32_t argument = hal_mem_read32(object + 0xDCu);
    const uint32_t resolved = uni_8c0a3806(argument);
    /* 22 del cuerpo mas el coste que deja 0x8C0A3806 (38/40). */
    uni_interp_resolve_slot_cycles = 22u + uni_8c0a3806_cycles;
    return resolved;
}

/* 0x8C0BC976. Leaf, called from the Sec4 interpreter at 0x8C09625E. Sibling of
 * uni_select_script_section: same row byte at 0x8C35B058, same 0x98 record
 * stride, same three flag masks. It reads the +4 field of each record instead,
 * then indexes the table that field points at and returns a pointer into it.
 *
 * The three masks are tested as independent ifs, not as an else-if chain, so
 * when a flags value matches more than one the LAST match wins. That is the
 * opposite of the ordered precedence uni_select_script_section documents, and
 * it is the original's shape, not a simplification.
 *
 * An entry of 0xFFFF falls back to entry 0 of the same table. If no mask
 * matches at all the original never writes its slot local and proceeds on
 * whatever the stack held; callers are expected not to do that, and the
 * comparison suite only exercises flags that match.
 */
uint32_t uni_select_table_entry(uint32_t flags, uint32_t selector, uint32_t index)
{
    const uint32_t row = hal_mem_read8(0x8C35B058u + (selector & 0xFFFFu));
    uint32_t slot = 0u;
    if ((flags & 0x00008300u) != 0u) slot = hal_mem_read32(0x8C35B204u + row * 0x98u);
    if ((flags & 0x00600C00u) != 0u) slot = hal_mem_read32(0x8C35B20Cu + row * 0x98u);
    if ((flags & 0x01803000u) != 0u) slot = hal_mem_read32(0x8C35B214u + row * 0x98u);
    uint32_t entry = hal_mem_read16(slot + (index & 0xFFu) * 2u);
    if (entry == 0xFFFFu) entry = hal_mem_read16(slot);
    return slot + entry;
}

/* 0x8C0B1788. Called from the Sec4 interpreter at 0x8C096474, on the control
 * code 0x20 path. A thin forwarder: it reads the long at object+16 into a stack
 * slot it never reads back, then tail-calls 0x8C079A54 with the object and
 * returns whatever that returns. The dead load is still an observable external
 * read, so it stays.
 *
 * A synthetic comparison verifies this forwarding path with a valid heap/list
 * state. A captured actor alone is insufficient: its +0x10 node points into a
 * heap whose allocator BSS is absent from the actor/UNI fixture, so the original
 * free-list traversal follows zeroed links. Captured-runtime equivalence remains
 * open until that allocator state is captured as well.
 */
uint32_t uni_interp_forward_object(uint32_t object)
{
    (void)hal_mem_read32(object + 16u);
    return uni_extern_8c079a54(object);
}

/* 0x8C096074. Lift of the Sec4 interpreter. The scheduled callback receives
 * the fighter-context object, whose +0x10 is the actor. Calls absent from this
 * translation remain explicit SH-4 bridges; opcode handlers already lifted in
 * this module execute as C. */
static uint32_t uni_sec4_invoke(const UniSec4Calls *calls, uint32_t target,
    unsigned count, uint32_t r4, uint32_t r5, uint32_t r6)
{
    return uni_sec4_original_call(calls, target, count, r4, r5, r6);
}

static uint32_t uni_sec4_dispatch(uint32_t handler, uint32_t cursor,
    uint32_t actor, uint32_t context, const UniSec4Calls *calls)
{
    switch (handler) {
    case 0x8C097E38u: return uni_script_a000(cursor, actor, context);
    case 0x8C097EA0u:
        if (calls->invoke_many) return uni_script_a002(cursor, actor, context, calls);
        return uni_sec4_invoke(calls, handler, 3u, cursor, actor, context);
    case 0x8C097F58u:
        if (calls->invoke_many) return uni_script_a003(cursor, actor, context, calls);
        return uni_sec4_invoke(calls, handler, 3u, cursor, actor, context);
    case 0x8C097E5Au: return uni_script_a001(cursor, actor, context);
    case 0x8C09879Cu: return uni_script_a010(cursor, actor, context);
    case 0x8C098912u: return uni_script_a015(cursor, actor, context);
    case 0x8C0989DEu: return uni_script_a01a(cursor, actor, context);
    case 0x8C098A54u: return uni_script_a01b(cursor, actor, context);
    case 0x8C098094u: return uni_script_a006(cursor, actor, context);
    case 0x8C0980CEu: return uni_script_a007(cursor, actor, context);
    case 0x8C098160u: return uni_script_a00a(cursor, actor, context);
    case 0x8C098510u: return uni_script_a00d(cursor, actor, context);
    case 0x8C099684u: return uni_script_a031(cursor, actor, context, calls);
    case 0x8C0997CCu: return uni_script_a033(cursor, actor, context);
    case 0x8C09A126u: return uni_script_a042(cursor, actor, context);
    case 0x8C099846u: return uni_script_a034(cursor, actor, context);
    case 0x8C099886u: return uni_script_a035(cursor, actor, context);
    case 0x8C09811Au: return uni_script_a009(cursor, actor, context);
    case 0x8C0987CCu: return uni_script_a011(cursor, actor, context);
    case 0x8C099A48u: return uni_script_a03a(cursor, actor, context, calls);
    case 0x8C09B860u: return uni_script_a060(cursor, actor, context);
    case 0x8C09B892u: return uni_script_a061(cursor, actor, context);
    case 0x8C09A92Cu: return uni_script_a04d(cursor, actor, context);
    case 0x8C098B8Au: return uni_script_a01e(cursor, actor, context);
    case 0x8C098CD6u: return uni_script_a021(cursor, actor, context);
    case 0x8C099E34u: return uni_script_a03f(cursor, actor, context);
    case 0x8C09D8E8u: return uni_script_a093(cursor, actor, context);
    case 0x8C0995EEu: return uni_script_a02f(cursor, actor, context);
    case 0x8C098D44u: return uni_script_a022(cursor, actor, context);
    case 0x8C09C8F8u: return uni_script_a078(cursor, actor, context);
    case 0x8C09C6B8u: return uni_script_a075(cursor, actor, context);
    case 0x8C098AAEu: return uni_script_a01c(cursor, actor, context);
    case 0x8C098E20u: return uni_script_a024(cursor, actor, context);
    case 0x8C099450u: return uni_script_a02c(cursor, actor, context);
    case 0x8C0991BEu: return uni_script_a029(cursor, actor, context, calls);
    case 0x8C099166u: return uni_script_a028(cursor, actor, context);
    case 0x8C09B6FCu: return uni_script_a05c(cursor, actor, context);
    case 0x8C09BE06u: return uni_script_a06a(cursor, actor, context);
    case 0x8C09BE64u: return uni_script_a06b(cursor, actor, context);
    case 0x8C09CC98u: return uni_script_a080(cursor, actor, context);
    default: return uni_sec4_invoke(calls, handler, 3u, cursor, actor, context);
    }
}

uint32_t uni_interpret_sec4(uint32_t context, const UniSec4Calls *calls)
{
    const uint32_t actor = hal_mem_read32(context + 0x10u);
    uint32_t mode = hal_mem_read32(actor + 0xDCu);
    uint32_t cursor;
    uint16_t history[32];
    unsigned history_count = 0u;

    if ((mode & 0x01803000u) != 0u) {
        (void)uni_sec4_invoke(calls, 0x8C0A4A78u, 1u, actor, 0u, 0u);
        const uint16_t state = (uint16_t)uni_sec4_invoke(calls, 0x8C09DF02u,
            1u, actor, 0u, 0u);
        if (state != 0xFFFFu) {
            hal_mem_write16(actor + 0xF0u, state);
            (void)uni_sec4_invoke(calls, 0x8C06EDDCu, 1u, actor, 0u, 0u);
        } else if (hal_mem_read16(actor + 0xF2u) != 0xFFFFu) {
            hal_mem_write16(actor + 0xF0u, hal_mem_read16(actor + 0xF2u));
            hal_mem_write16(actor + 0xF2u, 0xFFFFu);
            (void)uni_sec4_invoke(calls, 0x8C06EDDCu, 1u, actor, 0u, 0u);
        }
    }

    mode = hal_mem_read32(actor + 0xDCu);
    if ((mode & 0x01E03C00u) != 0u && hal_mem_read16(actor + 0x20u) == 0u) {
        (void)uni_place_object_from_source(actor, hal_mem_read32(actor + 0x5F4u));
    }
    (void)uni_sec4_invoke(calls, 0x8C082712u, 2u, actor, context, 0u);
    hal_mem_write8(actor + 0x438u,
        (uint8_t)(hal_mem_read8(actor + 0x438u) & 0x1Fu));
    if ((hal_mem_read32(actor + 0x270u) & 0x00049200u) != 0u) {
        (void)uni_script_a029(0u, actor, context, calls);
        goto finalize_state;
    }
    if ((hal_mem_read32(actor + 0x494u) & 0x08000000u) != 0u &&
        (hal_mem_read32(actor + 0x498u) & 0x20u) != 0u) {
        (void)uni_script_a029(0u, actor, context, calls);
        goto finalize_state;
    }

    hal_mem_write8(actor + 0x438u, (uint8_t)(hal_mem_read8(actor + 0x438u) | 0x20u));
    hal_mem_write16(actor + 0xF2u, 0xFFFFu);
    (void)hal_mem_read8(actor + 0x438u);
    (void)uni_sec4_invoke(calls, 0x8C09E974u, 1u, actor, 0u, 0u);
    if ((hal_mem_read8(actor + 0x438u) & 1u) != 0u) {
        const uint32_t table = uni_select_table_entry(hal_mem_read32(actor + 0xDCu),
            hal_mem_read16(actor + 0xEAu), hal_mem_read8(actor + 0xF7u));
        const uint16_t count = hal_mem_read16(table);
        if (hal_mem_read16(actor + 0xECu) < count) {
            const uint32_t entry = table + 4u + (uint32_t)count * 4u + 2u;
            hal_mem_write16(actor + 0x482u, hal_mem_read16(entry));
        }
        hal_mem_write32(actor + 0x3FCu, uni_resolve_script_entry(
            hal_mem_read16(actor + 0xEAu), hal_mem_read32(actor + 0xDCu),
            hal_mem_read16(actor + 0x482u)));
        hal_mem_write8(actor + 0x438u,
            (uint8_t)(hal_mem_read8(actor + 0x438u) & 0x1Fu));
        hal_mem_write16(actor + 0x404u, 0u);
    }
    hal_mem_write16(actor + 0x400u, (uint16_t)(hal_mem_read16(actor + 0x400u) + 1u));
    hal_mem_write32(actor + 0x410u, 0u);
    hal_mem_write16(actor + 0x46Cu, 0u);
    hal_mem_write32(actor + 0x470u, 0u);
    hal_mem_write32(actor + 0x474u, 0u);
    cursor = hal_mem_read32(actor + 0x3F8u);

    for (;;) {
        uint16_t opcode = hal_mem_read16(cursor);
        uint32_t result;
        cursor += 2u;
        if (opcode == 0xFFFFu) goto count_exit;
        if ((opcode & 0xF000u) != 0xA000u) {
            (void)uni_sec4_invoke(calls, 0x8C0950EEu, 0u, 0u, 0u, 0u);
            return 0u;
        }
        result = uni_sec4_dispatch(hal_mem_read32(0x8C12B0B0u +
            (uint32_t)(opcode & 0x0FFFu) * 4u), cursor, actor, context, calls);
        cursor += (result & 0x0Fu) * 2u;
        if ((result & 0xF0u) == 0x20u) {
            mode = hal_mem_read32(actor + 0xDCu);
            if ((mode & 0x00600C00u) != 0u)
                result = uni_sec4_invoke(calls, 0x8C0B162Cu, 1u, actor, 0u, 0u);
            else if ((mode & 0x01803000u) != 0u)
                result = uni_sec4_invoke(calls, 0x8C0B1788u, 1u, actor, 0u, 0u);
            return result;
        }
        if ((result & 0xF0u) == 0x10u) goto count_exit;
        if (history_count < 32u) history[history_count++] = opcode & 0x0FFFu;
        else {
            memmove(history, history + 1u, 31u * sizeof(history[0]));
            history[31] = opcode & 0x0FFFu;
        }
    }

count_exit:
    hal_mem_write16(actor + 0x404u,
        (uint16_t)(hal_mem_read16(actor + 0x404u) + 1u));
finalize_state:
    mode = hal_mem_read32(actor + 0xDCu);
    if ((mode & 0x00000300u) != 0u) {
        hal_mem_write8(actor + 0x3E9u, 0u);
        return 0x3E9u;
    } else if ((mode & 0x00608C00u) != 0u) {
        const uint32_t resolved = uni_interp_resolve_slot(actor);
        hal_mem_write8(resolved + 0x3E9u,
            (uint8_t)(hal_mem_read8(resolved + 0x3E9u) | hal_mem_read8(actor + 0x300u)));
        return resolved;
    }
    return 0u;
}


/* Compatibility name used by the animation/contact recovery for 0x8C095FD6.
 * Keep one implementation of the original function. */
uint32_t uni_restart_saved_script(uint32_t object)
{
    return uni_object_commit_script_slot(object);
}

/* 0x8C0BCEE8 | uni_select_external_parameters | verified
 * Runtime descriptor field +0x34, not the direct Sec3 getter.
 */
uint32_t uni_select_external_parameters(uint32_t selector)
{
    uint32_t row = hal_mem_read8(0x8C35B058u + (selector & 0xFFFFu));
    return hal_mem_read32(0x8C35B21Cu + row * 0x98u);
}

/* 0x8C0BCF20 | uni_resolve_external_parameter | verified
 * Both ABI arguments are truncated to bytes before selection/indexing.
 */
uint32_t uni_resolve_external_parameter(uint32_t selector, uint32_t index)
{
    uint32_t table = uni_select_external_parameters(selector & 0xFFu);
    if (table == 0u) return 0u;
    uint32_t offset = hal_mem_read16(table + (index & 0xFFu)*2u);
    return offset == 0xFFFFu ? 0u : table + offset;
}

/* 0x8C0A3614 | uni_opponent_side | verified
 * Original invalid-side fallback is zero, including side 2/3.
 */
uint32_t uni_opponent_side(uint32_t side)
{
    return side == 0u ? 1u : 0u;
}

/* 0x8C0A3644 | uni_descriptor_opponent_side | verified */
uint32_t uni_descriptor_opponent_side(uint32_t descriptor)
{
    return uni_opponent_side((descriptor & 0xCu) >> 2);
}

/* 0x8C0A377A | uni_descriptor_fighter_context | verified */
uint32_t uni_descriptor_fighter_context(uint32_t descriptor)
{
    return hal_mem_read32(0x8C27CC0Cu + ((descriptor & 0xCu) >> 2)*0x1F8u
                          + ((descriptor & 0x30u) >> 4)*4u);
}

/* 0x8C0A3806. Resolve the fighter context and return its +0x10 field. */
uint32_t uni_8c0a3806(uint32_t descriptor)
{
    const uint32_t context = uni_descriptor_fighter_context(descriptor);
    /* 14/16 del cuerpo mas 24 de 0x8C0A377A. */
    uni_8c0a3806_cycles = context == 0u ? 38u : 40u;
    return context == 0u ? 0u : hal_mem_read32(context + 0x10u);
}

/* 0x8C0D0C60. Select a context table row by descriptor side and byte index. */
uint32_t uni_8c0d0c60(uint32_t descriptor, uint32_t selector)
{
    const uint32_t side = (descriptor & 0xCu) >> 2;
    return hal_mem_read32(0x8C27CC3Cu + side * 0x1F8u + (selector & 0xFFu) * 4u);
}

/* 0x8C0A37B8 | uni_descriptor_opponent_context | verified */
uint32_t uni_descriptor_opponent_context(uint32_t descriptor)
{
    uint32_t side = uni_descriptor_opponent_side(descriptor) & 0xFFu;
    return hal_mem_read32(0x8C27CBF8u + side*0x1F8u);
}

/* 0x8C0A422E | uni_fighter_horizontal_distance | verified
 * Original converts a signed-word difference to float, fabs, then ftrc.
 * All possible differences fit exactly in binary32 (magnitude <=65535),
 * so unsigned absolute value preserves the original integer result.
 */
uint32_t uni_fighter_horizontal_distance(uint32_t descriptor)
{
    uint32_t own_context = uni_descriptor_fighter_context(descriptor);
    uint32_t other_context = uni_descriptor_opponent_context(descriptor);
    uint32_t own = hal_mem_read32(own_context + 0x10u);
    uint32_t other = hal_mem_read32(other_context + 0x10u);
    uint32_t own_x = hal_mem_read16(own);
    uint32_t other_x = hal_mem_read16(other);
    if (own_x & 0x8000u) own_x |= 0xFFFF0000u;
    if (other_x & 0x8000u) other_x |= 0xFFFF0000u;
    uint32_t delta = own_x - other_x;
    return (delta & 0x80000000u) ? 0u - delta : delta;
}

/* 0x8C07FF10 | uni_normal_attack_is_far | verified
 * Button masks have ordered priority, with column zero as default.
 * Original has no NULL guard for missing external parameter record 5.
 */
uint32_t uni_normal_attack_is_far(uint32_t object, uint32_t buttons)
{
    uint32_t selector = hal_mem_read16(object + 0xEAu);
    uint32_t table = uni_resolve_external_parameter(selector, 5u);
    buttons &= 0xFFFFu;
    uint32_t column = (buttons & 0x100u) ? 0u : (buttons & 0x200u) ? 1u
                    : (buttons & 0x400u) ? 2u : (buttons & 0x800u) ? 3u : 0u;
    uint32_t descriptor = hal_mem_read32(object + 0xDCu);
    uint32_t distance = uni_fighter_horizontal_distance(descriptor) & 0xFFFFu;
    uint32_t threshold = hal_mem_read16(table + column*2u) * 2u;
    return distance >= threshold ? 1u : 0u;
}

/* 0x8C0B4C86 | uni_record_contact_pair | lifted from the original SH-4.
 * Mutates the two box flags, appends the ordered pair records to the active
 * fighter queues, and marks the attack actor's contact word. Keep accesses
 * explicit: their order is part of the observable queue behavior.
 */
uint32_t uni_record_contact_pair(uint32_t attack_box, uint32_t defense_box)
{
    uint32_t attack_object = hal_mem_read32(0x8C35A9A8u);
    uint8_t selector_flag = hal_mem_read8(attack_object + 0x8Cu);
    uint8_t flags = hal_mem_read8(attack_box + 5u);
    if (selector_flag & 2u) hal_mem_write8(attack_box + 5u, (uint8_t)(flags | 0x40u));
    else hal_mem_write8(attack_box + 5u, (uint8_t)(flags & 0xBFu));

    uint32_t defender_object = hal_mem_read32(0x8C35A9D8u);
    uint8_t defender_flag = hal_mem_read8(defender_object + 0x8Cu);
    flags = hal_mem_read8(defense_box + 5u);
    if (defender_flag & 2u) hal_mem_write8(defense_box + 5u, (uint8_t)(flags | 0x40u));
    else hal_mem_write8(defense_box + 5u, (uint8_t)(flags & 0xBFu));

    uint32_t attack_base_for_defense = hal_mem_read32(0x8C35A9BCu);
    uint32_t defense_record = attack_base_for_defense + 72u;
    uint32_t attack_base_for_attack = hal_mem_read32(0x8C35A9BCu);
    uint32_t attack_record = attack_base_for_attack + 88u;
    (void)attack_record; /* original reads this queue pointer before the 0x9EC pair */
    uint32_t defense_base_for_attack = hal_mem_read32(0x8C35A9ECu);
    (void)defense_base_for_attack; /* original preloads the unused 0x9EC+72 pointer */
    uint32_t defense_base_for_defense = hal_mem_read32(0x8C35A9ECu);
    uint32_t defense_queue_record = defense_base_for_defense + 88u;
    uint32_t attack_queue_record = defense_record;

    hal_mem_write8(defense_queue_record, 1u);
    hal_mem_write8(defense_queue_record + 1u, hal_mem_read8(attack_box + 4u));
    hal_mem_write8(defense_queue_record + 2u, hal_mem_read8(attack_box + 5u));
    hal_mem_write8(defense_queue_record + 3u, hal_mem_read8(attack_box + 6u));
    hal_mem_write32(defense_queue_record + 4u, hal_mem_read32(0x8C35A9ACu));
    hal_mem_write32(defense_queue_record + 8u, hal_mem_read32(0x8C35A9A8u));
    hal_mem_write8(defense_queue_record + 12u, hal_mem_read8(defense_box + 4u));
    hal_mem_write8(defense_queue_record + 13u, hal_mem_read8(defense_box + 5u));

    if (!(hal_mem_read8(defense_record) & 1u)) {
        hal_mem_write8(attack_queue_record, 1u);
        hal_mem_write8(attack_queue_record + 1u, hal_mem_read8(defense_box + 4u));
        hal_mem_write8(attack_queue_record + 2u, hal_mem_read8(defense_box + 5u));
        hal_mem_write8(attack_queue_record + 3u, hal_mem_read8(defense_box + 6u));
        hal_mem_write32(attack_queue_record + 4u, hal_mem_read32(0x8C35A9DCu));
        hal_mem_write32(attack_queue_record + 8u, hal_mem_read32(0x8C35A9D8u));
        hal_mem_write8(attack_queue_record + 12u, hal_mem_read8(attack_box + 4u));
        hal_mem_write8(attack_queue_record + 13u, hal_mem_read8(attack_box + 5u));
    }

    uint32_t result_base = hal_mem_read32(0x8C35A9BCu);
    (void)hal_mem_read32(0x8C35A9BCu);
    uint16_t result = hal_mem_read16(result_base + 0x90u);
    result |= 1u;
    hal_mem_write16(result_base + 0x90u, result);
    return result;
}

/* 0x8C0A500C | field selection and flag-controlled single-precision scales.
 * The field meanings remain caller/category dependent; keep this helper's
 * contract at the raw signed parameter level established by the consumer map.
 */
uint32_t uni_combat_scaled_parameter(uint32_t selector, uint32_t flags,
    uint32_t record, uint32_t category)
{
    uint32_t field = category == 1u ? 3u :
                     (category == 2u || category == 3u) ? 8u : 2u;
    uint32_t raw = uni_read_external_combat_parameter(selector, record, field) & 0xFFFFu;
    float value = (raw & 0x8000u) ? (float)raw - 65536.0f : (float)raw;
    /* The guest scans all 32 flag bits in ascending order. Each recognized
     * bit scales the current signed word, truncates with FTRC, and stores back
     * to a word before the next bit (bits 0, 2, 11, and 26 respectively). */
    for (uint32_t bit = 0; bit < 32u; ++bit) {
        if (!(flags & (1u << bit))) continue;
        const float scale = bit == 0u ? 1.25f :
                            (bit == 2u || bit == 11u) ? 1.125f :
                            bit == 26u ? 1.5f : 0.0f;
        if (scale == 0.0f) continue;
        volatile float rounded = value * scale;
        value = (float)(int16_t)(int32_t)rounded;
    }
    uint32_t low = (uint32_t)(int32_t)value & 0xFFFFu;
    return low & 0x8000u ? low | 0xFFFF0000u : low;
}

/* 0x8C0A522C | receiver-dependent parameter table scale returned in FR0. */
float uni_combat_receiver_scale(uint32_t receiver_selector,
    uint32_t parameter_selector, uint32_t record_index)
{
    const uint32_t class_index = (receiver_selector & 0x0Cu) >> 2;
    const uint32_t parameter_class = hal_mem_read8(0x8C27CBABu + class_index * 0x1F8u);
    if (parameter_class <= 2u)
        return 1.0f;
    if (uni_read_external_combat_parameter(parameter_selector, record_index, 1u) == 0u)
        return 1.0f;

    const uint32_t half_class = parameter_class >> 1;
    const float numerator = 75.0f - (float)(half_class * 5u);
    volatile float scale = numerator / 100.0f;
    return scale;
}

/* 0x8C0A52CA | receiver-table value selects one of three float bucket scales. */
float uni_combat_damage_bucket_scale(uint32_t receiver_selector)
{
    const uint32_t row = (receiver_selector & 0x0Cu) >> 2;
    const uint32_t group = (receiver_selector & 0x30u) >> 4;
    const uint32_t mapped = 0x8C27CCA0u + row * 0x1F8u + group * 32u + 8u;
    const uint32_t signed_value = uni_sign_extend_word(hal_mem_read16(mapped));
    volatile float normalized = (float)(int32_t)signed_value / 112.0f;
    volatile float threshold = normalized * 100.0f;

    for (uint32_t bucket = 0; bucket != 3u; ++bucket) {
        const uint32_t entry = 0x8C111494u + bucket * 8u;
        const uint32_t breakpoint_bits = hal_mem_read32(entry);
        const uint32_t scale_bits = hal_mem_read32(entry + 4u);
        float breakpoint, scale;
        memcpy(&breakpoint, &breakpoint_bits, sizeof breakpoint);
        memcpy(&scale, &scale_bits, sizeof scale);
        if (!(breakpoint > threshold))
            return scale;
    }
    return 1.0f;
}

/* Cycle counts follow the emitted SH-4 basic blocks, excluding interrupts.
 * Read-only timing companions preserve the same table/gate inputs as the lift.
 */
static uint32_t uni_parameter_resolver_cycles(uint32_t selector, uint32_t index)
{
    uint32_t table = uni_select_external_parameters(selector & 0xFFu);
    if (!table) return 41u;
    return hal_mem_read16(table + (index & 0xFFu) * 2u) == 0xFFFFu ? 54u : 57u;
}

static uint32_t uni_parameter_read_cycles(uint32_t selector, uint32_t field)
{
    uint32_t cost = uni_parameter_resolver_cycles(selector, 0u);
    uint32_t base = uni_resolve_external_parameter(selector, 0u);
    field &= 0xFFu;
    if (!base) return cost + 27u;
    if (field >= 16u) return cost + 42u;
    return cost + 47u + (field < 10u ? 5u : (field < 14u ? 4u : 7u));
}

uint32_t uni_combat_scaled_parameter_cycles(uint32_t selector, uint32_t flags,
    uint32_t category)
{
    uint32_t category_cost = category == 0u ? 14u : category == 1u ? 16u :
        category == 2u ? 18u : category == 3u ? 20u : 21u;
    uint32_t field = category == 1u ? 3u :
        (category == 2u || category == 3u) ? 8u : 2u;
    /* 504 = call/setup 8+3+4, first loop gate 5, 32 empty-bit
     * iterations 479, and return 5. Set bits add their dispatch/scale delta. */
    uint32_t cost = category_cost + uni_parameter_read_cycles(selector, field) + 504u;
    for (uint32_t bit = 0u; bit < 32u; ++bit) {
        if (!(flags & (1u << bit))) continue;
        cost += bit == 0u ? 14u : bit == 2u ? 16u : bit == 11u ? 18u :
            bit == 26u ? 20u : 12u;
    }
    return cost;
}

uint32_t uni_combat_receiver_scale_cycles(uint32_t receiver_selector,
    uint32_t parameter_selector, uint32_t record_index)
{
    uint32_t row = (receiver_selector & 0xCu) >> 2;
    if (hal_mem_read8(0x8C27CBABu + row * 0x1F8u) <= 2u) return 35u;
    uint32_t value = uni_read_external_combat_parameter(parameter_selector, record_index, 1u);
    return uni_parameter_read_cycles(parameter_selector, 1u) +
        ((value & 0xFFu) == 0u ? 47u : 60u);
}

uint32_t uni_combat_damage_bucket_scale_cycles(uint32_t receiver_selector)
{
    uint32_t row = (receiver_selector & 0xCu) >> 2;
    uint32_t group = (receiver_selector & 0x30u) >> 4;
    int32_t value = (int16_t)hal_mem_read16(0x8C27CCA0u + row * 0x1F8u + group * 32u + 8u);
    volatile float normalized = (float)value / 112.0f;
    volatile float threshold = normalized * 100.0f;
    for (uint32_t bucket = 0u; bucket < 3u; ++bucket) {
        uint32_t bits = hal_mem_read32(0x8C111494u + bucket * 8u);
        float breakpoint;
        memcpy(&breakpoint, &bits, sizeof breakpoint);
        if (!(breakpoint > threshold)) return 115u + bucket * 21u;
    }
    return 161u;
}

/* 0x8C0A5378 | computes and clamps the negative health effect.
 * Keep the two independent RNG/parameter contributions and single-precision
 * operation boundaries explicit: SH-4 executes FTRC after the random scale,
 * then combines that signed short with the parameter byte before applying
 * receiver and bucket scales, and finally truncates the base parameter product.
 */
int32_t uni_combat_compute_damage_effect_timed(uint32_t selector, uint32_t flags,
    uint32_t record, uint32_t receiver_selector, uint32_t parameter_selector,
    uint32_t parameter_flags, uint32_t record_index, uint32_t category, uint32_t *cycles)
{
    (void)record;
    uint32_t cost = uni_combat_scaled_parameter_cycles(parameter_selector, parameter_flags, category);
    const int32_t base = uni_sign_extend_word(uni_combat_scaled_parameter(
        parameter_selector, parameter_flags, record_index, category));
    if (base == 0) {
        if (cycles) *cycles = cost + 30u;
        return 0;
    }
    /* Own calculator blocks total 115 before the two final branch deltas.
     * Byte-lane helper costs resolver +33 (low) or +34 (high). */
    cost += 115u + uni_parameter_resolver_cycles(flags, 1u) + 33u +
        ((selector & 0x0100u) ? 1u : 0u) +
        uni_combat_receiver_scale_cycles(receiver_selector, parameter_selector, record_index) +
        uni_combat_damage_bucket_scale_cycles(selector);

    /* 0x8C0BCF8C(selector, flags, 0) returns the selected lane of word 0
     * in record table 1. This inlines its established byte-lane contract.
     */
    const uint32_t parameter_word = uni_resolve_external_parameter(flags, 1u);
    const uint16_t packed = hal_mem_read16(parameter_word);
    const int32_t parameter_byte = (int32_t)((selector & 0x0100u)
        ? (packed >> 8) : (packed & 0xFFu));

    uint32_t random_state = hal_mem_read32(0x8C1327ECu);
    random_state = random_state * 0x41C64E6Du + 0x3039u;
    hal_mem_write32(0x8C1327ECu, random_state);
    const int32_t random_value = (int32_t)((random_state >> 16) & 0x7FFFu);
    int32_t random_term = (int32_t)((float)random_value * 0.000274658203125f);
    random_term -= 4;

    const float receiver_scale = uni_combat_receiver_scale(receiver_selector,
        parameter_selector, record_index);
    const float bucket_scale = uni_combat_damage_bucket_scale(selector);
    volatile float combined = (float)(parameter_byte + random_term) / 100.0f;
    volatile float receiver_scaled = combined * receiver_scale;
    volatile float bucket_scaled = receiver_scaled * bucket_scale;
    volatile float final_scaled = (float)base * bucket_scaled;
    int32_t result = (int32_t)final_scaled;
    result = (int16_t)result;
    cost += result < 1 ? 2u : 1u;
    if (result < 1)
        result = 1;
    result = -result;
    cost += (receiver_selector & 0x00100000u) ? 2u : 1u;
    if ((receiver_selector & 0x00100000u) != 0u)
        result = -1;
    if (cycles) *cycles = cost;
    return result;
}

int32_t uni_combat_compute_damage_effect(uint32_t selector, uint32_t flags,
    uint32_t record, uint32_t receiver_selector, uint32_t parameter_selector,
    uint32_t parameter_flags, uint32_t record_index, uint32_t category)
{
    return uni_combat_compute_damage_effect_timed(selector, flags, record,
        receiver_selector, parameter_selector, parameter_flags, record_index, category, 0);
}

/* 0x8C0A4410 | dispatches the ordered, runtime-selected input predicates.
 * Callback bodies stay at their original guest addresses; this lift recovers
 * table selection, selector-byte updates, signed-short rejection and stack
 * locals without reclassifying the individual action conditions.
 */
int32_t uni_select_input_action(uint32_t actor, uint32_t frame_sp, uint32_t saved_pr,
    const UniActionCandidateCalls *calls)
{
    const uint32_t action_flags_offset = hal_mem_read16(0x8C0A442Cu);
    uint32_t table;
    uint32_t count;
    if ((hal_mem_read32(actor + action_flags_offset) & 1u) != 0u) {
        count = 6u;
        table = hal_mem_read32(0x8C0A4430u);
    } else {
        const uint32_t state_offset = hal_mem_read16(0x8C0A449Au);
        const uint32_t state_flags = hal_mem_read32(actor + state_offset);
        const uint32_t mask = hal_mem_read32(0x8C0A449Cu);
        if ((state_flags & mask) != 0u) {
            count = 8u;
            table = hal_mem_read32(0x8C0A44A0u);
        } else {
            count = 21u;
            table = hal_mem_read32(0x8C0A44A4u);
        }
    }

    hal_mem_write32(frame_sp + 20u, saved_pr);
    hal_mem_write32(frame_sp + 16u, actor);
    hal_mem_write32(frame_sp, table);
    hal_mem_write32(frame_sp + 4u, count);
    hal_mem_write32(frame_sp + 8u, 0u);
    const uint32_t selector_byte = hal_mem_read32(0x8C0A44A8u);
    for (uint32_t index = 0u; index < count; ++index) {
        hal_mem_write8(selector_byte, (uint8_t)index);
        const uint32_t target = hal_mem_read32(table + index * 4u);
        const uint32_t raw = calls->invoke(calls->context, target, actor,
            frame_sp, 0x8C0A4470u);
        hal_mem_write16(frame_sp + 14u, (uint16_t)raw);
        const uint32_t result = uni_sign_extend_word(raw);
        if (result != 0xFFFFFFFFu)
            return (int32_t)result;
        hal_mem_write32(frame_sp + 8u, index + 1u);
    }
    return -1;
}

/* 0x8C07794C | candidate 19 in the 21-entry table.
 * If actor+0x494 bit 27 is clear, return the signed halfword at +0xF2 and,
 * unless it is 0xFFFF, replace it with 0xFFFF. Keep the guest field unnamed.
 */
int32_t uni_action_candidate_consume_pending_f2(uint32_t actor)
{
    if ((hal_mem_read32(actor + 0x494u) & 0x08000000u) != 0u)
        return -1;
    const uint32_t value = hal_mem_read16(actor + 0xF2u);
    if (value == 0xFFFFu)
        return -1;
    hal_mem_write16(actor + 0xF2u, 0xFFFFu);
    return (int32_t)uni_sign_extend_word(value);
}

/* 0x8C07799C | candidate 20 in the 21-entry table; same gate/contract as
 * 0x8C07794C, but consumes the independent halfword at actor+0xF4.
 */
int32_t uni_action_candidate_consume_pending_f4(uint32_t actor)
{
    if ((hal_mem_read32(actor + 0x494u) & 0x08000000u) != 0u)
        return -1;
    const uint32_t value = hal_mem_read16(actor + 0xF4u);
    if (value == 0xFFFFu)
        return -1;
    hal_mem_write16(actor + 0xF4u, 0xFFFFu);
    return (int32_t)uni_sign_extend_word(value);
}

/* 0x8C077A44 | candidate 3 (6-table), 1 (8-table), 2 (21-table).
 * The original calls its command helper only when neither actor+0x49C mask
 * bit is set, after a 12-byte stack prologue; accept its low word unless FFFF.
 */
static int32_t uni_action_candidate_input_call(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls, uint32_t target, uint32_t return_pc)
{
    if ((hal_mem_read32(actor + 0x49Cu) & 0x08000100u) != 0u)
        return -1;
    const uint32_t result = calls->invoke_nested
        ? calls->invoke_nested(calls->context, target, actor, frame_sp - 12u,
            return_pc, 1180u, hal_mem_read32(actor + 0x49Cu), actor, target)
        : calls->invoke(calls->context, target, actor, frame_sp - 12u, return_pc);
    if ((result & 0xFFFFu) == 0xFFFFu)
        return -1;
    return (int32_t)uni_sign_extend_word(result);
}

int32_t uni_action_candidate_input_08000100(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    return uni_action_candidate_input_call(actor, frame_sp, calls,
        0x8C080D84u, 0x8C077A68u);
}

int32_t uni_action_candidate_input_080d10(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    return uni_action_candidate_input_call(actor, frame_sp, calls,
        0x8C080D10u, 0x8C077AC0u);
}

/* 0x8C0779EC | candidate 2 in the 6-entry table; shares the +49C gate. */
int32_t uni_action_candidate_input_080a6c(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    return uni_action_candidate_input_call(actor, frame_sp, calls,
        0x8C080A6Cu, 0x8C077A10u);
}

/* 0x8C077BFC | candidate 8 in the 21-entry table; shares the +49C gate. */
int32_t uni_action_candidate_input_080cd0(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    return uni_action_candidate_input_call(actor, frame_sp, calls,
        0x8C080CD0u, 0x8C077C28u);
}

/* 0x8C077C4E | candidate 9; successful helper results set two actor bytes. */
int32_t uni_action_candidate_input_080842(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    if ((hal_mem_read32(actor + 0x49Cu) & 0x08000100u) != 0u)
        return -1;
    const uint32_t result = calls->invoke_nested
        ? calls->invoke_nested(calls->context, 0x8C080842u, actor,
            frame_sp - 12u, 0x8C077C80u, 1180u,
            hal_mem_read32(actor + 0x49Cu), actor, 0x8C080842u)
        : calls->invoke(calls->context, 0x8C080842u,
            actor, frame_sp - 12u, 0x8C077C80u);
    if ((result & 0xFFFFu) == 0xFFFFu)
        return -1;
    hal_mem_write8(actor + 0xF6u, 2u);
    hal_mem_write8(actor + 0x57Du, 0u);
    return (int32_t)uni_sign_extend_word(result);
}

/* 0x8C077D82 | candidate 13 in the 21-entry table; shares the +49C gate. */
int32_t uni_action_candidate_input_080dd0(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    return uni_action_candidate_input_call(actor, frame_sp, calls,
        0x8C080DD0u, 0x8C077DB4u);
}

/* 0x8C077B92 | nested helper called by candidate 5 (0x8C077AF4) in the
 * 8-entry table. The literal pool contains +0xDC, +0xEC, and 0x8C0A36EA.
 * Preserve that guest lookup as a callback; a zero lookup result is still
 * tested at address +0x16, matching the SH-4's absolute read.
 */
int32_t uni_action_candidate_input_state_flags(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    const uint32_t action_state = hal_mem_read32(actor + 0xDCu);
    const uint32_t state = calls->invoke(calls->context, 0x8C0A36EAu,
        action_state, frame_sp - 12u, 0x8C077BA4u);
    if (hal_mem_read16(actor + 0xECu) == 0x4Eu)
        return 0;
    const uint32_t flags = hal_mem_read8(state + 0x16u);
    return (flags & 3u) == 3u ? 0 : -1;
}

/* 0x8C077D12 | candidate 12; rejects when actor+494 bit 0 is set. */
int32_t uni_action_candidate_input_080034(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    if ((hal_mem_read32(actor + 0x49Cu) & 0x08000100u) != 0u ||
        (hal_mem_read32(actor + 0x494u) & 1u) != 0u)
        return -1;
    const uint32_t result = calls->invoke_nested
        ? calls->invoke_nested(calls->context, 0x8C080034u, actor,
            frame_sp - 12u, 0x8C077D5Cu,
            hal_mem_read32(actor + 0x494u), 1172u, actor, 0x8C080034u)
        : calls->invoke(calls->context, 0x8C080034u,
            actor, frame_sp - 12u, 0x8C077D5Cu);
    if ((result & 0xFFFFu) == 0xFFFFu)
        return -1;
    return (int32_t)uni_sign_extend_word(result);
}

/* 0x8C077CB6 | candidate 10 in the 21-entry table; shares the +49C gate. */
int32_t uni_action_candidate_input_07ffd8(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    return uni_action_candidate_input_call(actor, frame_sp, calls,
        0x8C07FFD8u, 0x8C077CECu);
}

/* 0x8C077AF4 | candidate 5 in the 8-entry table. The original resolves the
 * action-state pointer, then invokes the same helper inside its local gate
 * routine a second time. Preserve both guest calls and their distinct frames.
 */
int32_t uni_action_candidate_input_state_94(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    const uint32_t action_state = hal_mem_read32(actor + 0xDCu);
    const uint32_t state = calls->invoke(calls->context, 0x8C0A36EAu,
        action_state, frame_sp - 16u, 0x8C077B06u);
    const uint32_t gate_state = calls->invoke(calls->context, 0x8C0A36EAu,
        action_state, frame_sp - 28u, 0x8C077BA4u);

    if (hal_mem_read16(actor + 0xECu) != 0x4Eu &&
        (hal_mem_read8(gate_state + 0x16u) & 3u) != 3u)
        return -1;
    if ((hal_mem_read8(state + 0x16u) & 3u) == 3u) {
        hal_mem_write8(actor + 0xF6u, 6u);
        return -1;
    }
    if ((hal_mem_read16(actor + 0x276u) & 0x80u) == 0u)
        return -1;
    hal_mem_write8(actor + 0xF6u, 6u);
    return 0x94;
}

/* 0x8C078768 | candidate 14 in the 21-entry table. The local helper at
 * 0x8C07880C validates the action-state gates; two guest helpers then select
 * action 37 or 38 according to bit 3 of the current action state.
 */
int32_t uni_action_candidate_input_078768(uint32_t actor, uint32_t frame_sp,
    const UniActionCandidateCalls *calls)
{
    if ((int8_t)calls->invoke(calls->context, 0x8C07880Cu, actor,
            frame_sp - 12u, 0x8C078774u) < 0)
        return -1;
    const uint32_t input = calls->invoke_nested
        ? calls->invoke_nested(calls->context, 0x8C0A4B16u, actor,
            frame_sp - 12u, 0x8C078794u, 0u,
            hal_mem_read32(actor + 0x494u), actor, 0x8C0A4B16u)
        : calls->invoke(calls->context, 0x8C0A4B16u, actor,
            frame_sp - 12u, 0x8C078794u);
    if ((int8_t)input == 0)
        return -1;

    const uint32_t action = (hal_mem_read32(actor + 0x48Cu) & 8u) != 0u
        ? 38u : 37u;
    const uint32_t result = calls->invoke_action
        ? calls->invoke_action(calls->context, 0x8C0B6440u, actor,
            frame_sp - 12u, action == 38u ? 0x8C0787BAu : 0x8C0787E0u,
            hal_mem_read32(actor + 0x48Cu), 0x48Cu, actor, 0x8C0B6440u,
            action, 0u, 0u)
        : calls->invoke_nested(calls->context, 0x8C0B6440u, actor,
            frame_sp - 12u, action == 38u ? 0x8C0787BAu : 0x8C0787E0u,
            action, 0u, 0u, 0u);
    return (result & 0xFFFFu) != 0u ? (int32_t)action : -1;
}

/* Sign extensions as unsigned two's-complement bit patterns, avoiding
 * implementation-defined casts and undefined left shifts of negative values.
 */
static uint32_t uni_sx8(uint32_t value)
{
    value &= 0xFFu;
    return value & 0x80u ? value | 0xFFFFFF00u : value;
}
static uint32_t uni_sx16(uint32_t value)
{
    value &= 0xFFFFu;
    return value & 0x8000u ? value | 0xFFFF0000u : value;
}

/* 0x8C082D78 | uni_decode_animation | lifted
 * Complete original body through RTS 0x8C0838F8/delay slot 0x8C0838FA.
 * The explicit bridge represents original function boundaries, not stubs.
 * Temporary ABI stack traffic is represented by C locals. All external
 * memory accesses retain guest addresses and their original widths.
 */
uint32_t uni_decode_animation(uint32_t state, uint32_t section10,
    uint32_t descriptors, uint32_t first_extras, uint32_t boxes,
    uint32_t second_extras, uint32_t object, const UniAnimationCalls *calls)
{
#define R8(a) hal_mem_read8(a)
#define R16(a) hal_mem_read16(a)
#define R32(a) hal_mem_read32(a)
#define W8(a,v) hal_mem_write8((a),(uint8_t)(v))
#define W16(a,v) hal_mem_write16((a),(uint16_t)(v))
#define W32(a,v) hal_mem_write32((a),(uint32_t)(v))
#define CALL(fn,n,a,b,c,d) calls->invoke(calls->context,(fn),(n),(a),(b),(c),(d))
    uint32_t cursor, value, word, active, index, slot, flags, target, body;
    W16(state + 0xEu, 0);
    W16(state + 0x10u, 0);
    cursor = section10 + R32(state);
    W8(state + 0x15u, R8(cursor)); ++cursor;
    value = R8(cursor); ++cursor;
    W16(state + 0xEu, R16(state + 0xEu) | ((value << 8) & 0xE000u));
    if (R16(state + 0xEu) & 0x2000u) W32(state + 4u, R32(state));
    for (index = 0; index < 10; ++index) {
        W8(state + 0x16u + index, R8(cursor)); ++cursor;
    }
    active = 1;
    if (R8(state + 0x1Eu) & 0x10u) active = 3;
    if (R8(state + 0x1Eu) & 0x20u) active |= 4;
    for (index = 0; index < 3; ++index) {
        slot = descriptors + index * 0x28u;
        W8(slot + 0x11u, 0);
        if (!(active & (1u << index))) continue;
        W8(slot + 0x11u, 1);
        W8(slot + 0x15u, 0);
        word = R16(cursor);
        W8(slot + 0x12u, 0);
        value = word >> 8;
        W8(slot + 0x12u, R8(slot + 0x12u) | ((value >> 2) & 3u));
        W8(slot + 0x12u, R8(slot + 0x12u) | (value & 0xF0u));
        W16(slot + 0xCu, 0);
        W16(slot + 0xCu, R16(slot + 0xCu) | (word & 0x3FFu));
        if (R16(slot + 0xCu) & 0x200u) W16(slot + 0xCu, R16(slot + 0xCu) | 0xFC00u);
        word = R16(cursor + 2u);
        W16(slot + 0xEu, 0);
        W16(slot + 0xEu, R16(slot + 0xEu) | (word & 0x3FFu));
        if (R16(slot + 0xEu) & 0x200u) W16(slot + 0xEu, R16(slot + 0xEu) | 0xFC00u);
        W16(slot + 0xEu, 0u - uni_sx16(R16(slot + 0xEu)));
        word = R16(cursor + 4u); cursor += 6;
        value = word >> 8;
        W8(slot + 0x15u, R8(slot + 0x15u) | ((value >> 2) & 3u));
        W8(slot + 0x18u, value >> 4);
        W16(slot + 8u, word & 0x3FFu);
    }
    W16(state + 0x10u, R16(cursor)); cursor += 2;
    for (index = 0; index < 4; ++index) {
        if (!(R8(state + 0x1Cu) & (1u << index))) continue;
        /* 082310 advances the caller's local cursor by one word. */
        word = R16(cursor); cursor += 2;
        slot = boxes + index * 10u;
        W8(slot + 4u, (word >> 8) & 0x7Fu);
        W8(slot + 5u, (word >> 15) << 2);
        W8(slot + 6u, word & 0x3Fu);
        W8(slot + 5u, R8(slot + 5u) | ((word >> 6) & 3u));
        word = R16(cursor);
        W16(slot, uni_sx8(word >> 8));
        W16(slot + 2u, uni_sx8(word));
        W16(slot, uni_sx16(R16(slot)) * 2u);
        W16(slot + 2u, uni_sx16(R16(slot + 2u)) * 2u);
        word = R16(cursor + 2u); cursor += 4;
        W8(slot + 7u, word >> 8);
        W8(slot + 8u, word);
        W8(slot + 9u, 0xFFu);
    }
    for (index = 4; index < 6; ++index) {
        if (!(R8(state + 0x1Cu) & (1u << index))) continue;
        slot = boxes + index * 10u;
        word = R16(cursor);
        W8(slot + 4u, word >> 8);
        W8(slot + 6u, word);
        W8(slot + 5u, 0);
        word = R16(cursor + 2u);
        W16(slot, uni_sx8(word >> 8));
        W16(slot + 2u, uni_sx8(word));
        W16(slot, uni_sx16(R16(slot)) * 2u);
        W16(slot + 2u, uni_sx16(R16(slot + 2u)) * 2u);
        word = R16(cursor + 4u); cursor += 6;
        W8(slot + 7u, word >> 8);
        W8(slot + 8u, word);
        W8(slot + 9u, 0xFFu);
    }
    for (index = 0; index < 3; ++index) {
        slot = descriptors + index * 0x28u;
        if (!R8(slot + 0x11u)) continue;
        flags = R32(state + 8u);
        target = R32(0x8C12A850u + R8(slot + 0x18u) * 4u);
        cursor += CALL(target, 3, cursor, slot + 0x18u, (flags & 0x180u) ? 0u : 1u, 0);
    }
    index = (R16(state + 0x10u) & 0xF0u) >> 4;
    value = R16(state + 0x10u) & 0xFu;
    if (!(R32(state + 8u) & 0x4800u)) {
        target = R32(0x8C12A7E0u + index * 4u);
        cursor += CALL(target, 3, cursor, first_extras, 1, 0);
        target = R32(0x8C12A7E0u + value * 4u);
        cursor += CALL(target, 3, cursor, first_extras, 2, 0);
    } else {
        target = R32(0x8C12A7E0u + index * 4u);
        cursor += CALL(target, 3, cursor, first_extras, 0, 0);
        target = R32(0x8C12A7E0u + value * 4u);
        cursor += CALL(target, 3, cursor, first_extras, 0, 0);
    }
    if (R16(state + 0x10u) & 0x4000u) {
        do {
            uint32_t x, y;
            word = R16(cursor); value = R16(cursor + 2u); cursor += 4;
            x = ((word & 0xFF00u) >> 7) | ((value & 0x8000u) >> 15);
            y = ((word & 0xFFu) << 1) | ((value & 0x4000u) >> 14);
            if (x & 0x100u) x |= 0xFF00u;
            if (y & 0x100u) y |= 0xFF00u;
            (void)CALL(0x8C082408u, 4, second_extras, value, uni_sx16(x) * 2u, uni_sx16(y) * 2u);
        } while (value & 0x2000u);
    }
    if (R16(state + 0x10u) & 0x8000u) {
        do {
            value = R16(cursor);
            word = R16(cursor + 2u); cursor += 4;
            value |= word << 16;
            (void)CALL(0x8C082528u, 2, second_extras, value, 0, 0);
        } while (word & 0x8000u);
    }
    (void)CALL(0x8C0C5FCCu, 1, object, 0, 0, 0);
    /* Original evaluates the style byte before the selector word. */
    value = R8(state + 0x16u) & 7u;
    word = uni_sx16(R16(object + 0xEAu));
    body = CALL(0x8C0BD30Eu, 3, word, 0, value, 0);
    if (!body) body = 0x8C12A7C0u;
    W8(boxes + 0x40u, R16(body) >> 8);
    W8(boxes + 0x42u, 0);
    word = R16(body + 2u);
    W16(boxes + 0x3Cu, uni_sx8(word >> 8));
    W16(boxes + 0x3Eu, uni_sx8(word));
    W16(boxes + 0x3Cu, uni_sx16(R16(boxes + 0x3Cu)) * 2u);
    W16(boxes + 0x3Eu, uni_sx16(R16(boxes + 0x3Eu)) * 2u);
    word = R16(body + 4u);
    W8(boxes + 0x43u, word >> 8);
    W8(boxes + 0x44u, word);
    if (!(R16(state + 0xEu) & 0xC000u)) W32(state, cursor - section10);
    else {
        if ((R16(state + 0xEu) & 0xC000u) == 0x8000u) W32(state + 4u, R32(state));
        W32(state, R32(state + 4u));
    }
    W8(boxes + 0x8Au, R8(state + 0x1Du) & 0x3Fu);
    value = R8(state + 0x1Bu) & 0xC0u;
    W8(boxes + 0x8Au, R8(boxes + 0x8Au) | value);
    W8(boxes + 0x8Du, R8(state + 0x1Bu) >> 6);
    value = (R8(state + 0x1Eu) >> 4) & 0xCu;
    W8(boxes + 0x8Du, R8(boxes + 0x8Du) | value);
    W8(boxes + 0x8Cu, R8(state + 0x18u));
    W8(boxes + 0x8Eu, R8(state + 0x1Bu) & 0xFu);
    if (!(R8(state + 0x1Bu) & 0x10u)) W16(boxes + 0x90u, R16(boxes + 0x90u) & 0xFFF7u);
    else W16(boxes + 0x90u, R16(boxes + 0x90u) | 8u);
    if (!(R8(state + 0x1Fu) & 0x10u)) W16(boxes + 0x90u, R16(boxes + 0x90u) & 0xFFBFu);
    else W16(boxes + 0x90u, R16(boxes + 0x90u) | 0x40u);
    if (!(R32(object + 0x498u) & 0x4000u)) W32(object + 0x49Cu, R32(object + 0x49Cu) & 0xFFFDFFFFu);
    else if (!(R8(state + 0x19u) & 2u)) W32(object + 0x49Cu, R32(object + 0x49Cu) | 0x20000u);
    else W32(object + 0x49Cu, R32(object + 0x49Cu) & 0xFFFDFFFFu);
    if (!(R8(state + 0x19u) & 2u)) W32(object + 0x498u, R32(object + 0x498u) & 0xFFFFBFFFu);
    else W32(object + 0x498u, R32(object + 0x498u) | 0x4000u);
    W32(object + 0x49Cu, R32(object + 0x49Cu) & 0xFFFFF3FFu);
    if (R8(state + 0x16u) & 0x80u) W32(object + 0x49Cu, R32(object + 0x49Cu) | 0x400u);
    if (R8(state + 0x16u) & 8u) W32(object + 0x49Cu, R32(object + 0x49Cu) | 0x800u);
    if (!(R8(state + 0x19u) & 0x40u)) {
        for (index = 0; index < 6; ++index) W8(boxes + index * 10u + 5u, R8(boxes + index * 10u + 5u) & 0xDFu);
    } else {
        for (index = 0; index < 6; ++index) W8(boxes + index * 10u + 5u, R8(boxes + index * 10u + 5u) | 0x20u);
    }
    if (R8(state + 0x19u) & 1u) W8(object + 0x8Cu, R8(object + 0x8Cu) ^ 2u);
#undef R8
#undef R16
#undef R32
#undef W8
#undef W16
#undef W32
#undef CALL
    return 0;
}

/* 0x8C08394C | uni_extra_noop | lifted */
uint32_t uni_extra_noop(uint32_t stream, uint32_t destination, uint32_t mode)
{
    (void)stream; (void)destination; (void)mode;
    return 0;
}
/* 0x8C084E7C | uni_descriptor_noop | lifted */
uint32_t uni_descriptor_noop(uint32_t stream, uint32_t destination, uint32_t mode)
{
    return uni_sec10_record_nop(stream, destination, mode);
}
/* 0x8C083966 | uni_extra_reset_channel | lifted */
uint32_t uni_extra_reset_channel(uint32_t stream, uint32_t destination, uint32_t mode)
{
    (void)stream;
    mode &= 0xFFu;
    if (mode == 1u) {
        hal_mem_write32(destination + 0x28u, 0);
        hal_mem_write32(destination + 0x18u, 0);
        hal_mem_write32(destination + 0x20u, 0);
        hal_mem_write32(destination + 0x40u, 0);
        hal_mem_write32(destination + 0x34u, 0);
        hal_mem_write8(destination + 0x30u, 1);
    } else if (mode == 2u) {
        hal_mem_write32(destination + 0x2Cu, 0);
        hal_mem_write32(destination + 0x1Cu, 0);
        hal_mem_write32(destination + 0x24u, 0);
        hal_mem_write32(destination + 0x44u, 0);
        hal_mem_write32(destination + 0x38u, 0);
        hal_mem_write8(destination + 0x31u, 1);
    }
    return 0;
}
/* 0x8C083B9C: low-nibble 5. The operand is read even for an unsupported
 * mode. SH-4 mov.w sign-extends before the two shll2 operations. Keep the
 * ordered clears and axis-byte write; these are effects on the actor channel,
 * not an assertion about its gameplay name. No runtime override installed. */
uint32_t uni_extra_scaled_channel16(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t value = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    mode &= 0xFFu;
    if (mode == 1u) {
        hal_mem_write32(destination + 0x28u, 0u);
        hal_mem_write32(destination + 0x20u, value << 4);
        hal_mem_write32(destination + 0x40u, 0u);
        hal_mem_write32(destination + 0x34u, 0u);
        hal_mem_write8(destination + 0x30u, 1u);
    } else if (mode == 2u) {
        hal_mem_write32(destination + 0x2Cu, 0u);
        hal_mem_write32(destination + 0x24u, value << 4);
        hal_mem_write32(destination + 0x40u, 0u);
        hal_mem_write32(destination + 0x38u, 0u);
        hal_mem_write8(destination + 0x31u, 1u);
    }
    return 2u;
}

/* 0x8C0839E8 | uni_extra_raw_channel16 | lifted */
uint32_t uni_extra_raw_channel16(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t value = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    mode &= 255u;
    if (mode == 1u) {
        hal_mem_write32(destination + 0x28u, value);
        hal_mem_write32(destination + 0x18u, 0u);
        hal_mem_write32(destination + 0x20u, 0u);
        hal_mem_write32(destination + 0x40u, 0u);
        hal_mem_write32(destination + 0x34u, 0u);
        hal_mem_write8(destination + 0x30u, 1u);
    } else if (mode == 2u) {
        hal_mem_write32(destination + 0x2Cu, value);
        hal_mem_write32(destination + 0x1Cu, 0u);
        hal_mem_write32(destination + 0x24u, 0u);
        hal_mem_write32(destination + 0x44u, 0u);
        hal_mem_write32(destination + 0x38u, 0u);
        hal_mem_write8(destination + 0x31u, 1u);
    }
    return 2u;
}

/* 0x8C083CF2 | uni_extra_flag4_channel16 | lifted */
uint32_t uni_extra_flag4_channel16(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t value = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    mode &= 255u;
    if (mode == 1u) {
        hal_mem_write32(destination + 0x28u, 0u);
        hal_mem_write32(destination + 0x18u, 0u);
        hal_mem_write32(destination + 0x20u, 0u);
        hal_mem_write32(destination + 0x40u, value);
        hal_mem_write32(destination + 0x34u, 0u);
        hal_mem_write8(destination + 0x30u, 4u);
    } else if (mode == 2u) {
        hal_mem_write32(destination + 0x2Cu, 0u);
        hal_mem_write32(destination + 0x1Cu, 0u);
        hal_mem_write32(destination + 0x24u, 0u);
        hal_mem_write32(destination + 0x44u, value);
        hal_mem_write32(destination + 0x38u, 0u);
        hal_mem_write8(destination + 0x31u, 4u);
    }
    return 2u;
}

/* 0x8C083A70 | uni_extra_scaled_channel256 | lifted */
uint32_t uni_extra_scaled_channel256(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t value = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    mode &= 255u;
    if (mode == 1u) {
        hal_mem_write32(destination + 0x28u, 0u);
        hal_mem_write32(destination + 0x18u, value << 8);
        hal_mem_write32(destination + 0x20u, 0u);
        hal_mem_write32(destination + 0x40u, 0u);
        hal_mem_write32(destination + 0x34u, 0u);
        hal_mem_write8(destination + 0x30u, 1u);
    } else if (mode == 2u) {
        hal_mem_write32(destination + 0x2Cu, 0u);
        hal_mem_write32(destination + 0x1Cu, value << 8);
        hal_mem_write32(destination + 0x24u, 0u);
        hal_mem_write32(destination + 0x44u, 0u);
        hal_mem_write32(destination + 0x38u, 0u);
        hal_mem_write8(destination + 0x31u, 1u);
    }
    return 2u;
}

/* 0x8C083AFC | uni_extra_scaled_pair16 | lifted */
uint32_t uni_extra_scaled_pair16(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t first = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    const uint32_t second = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream + 2u);
    mode &= 255u;
    if (mode == 1u) {
        hal_mem_write32(destination + 0x28u, 0u);
        hal_mem_write32(destination + 0x18u, first << 8);
        hal_mem_write32(destination + 0x20u, second << 4);
        hal_mem_write32(destination + 0x40u, 0u);
        hal_mem_write32(destination + 0x34u, 0u);
        hal_mem_write8(destination + 0x30u, 1u);
    } else if (mode == 2u) {
        hal_mem_write32(destination + 0x2Cu, 0u);
        hal_mem_write32(destination + 0x1Cu, first << 8);
        hal_mem_write32(destination + 0x24u, second << 4);
        hal_mem_write32(destination + 0x44u, 0u);
        hal_mem_write32(destination + 0x38u, 0u);
        hal_mem_write8(destination + 0x31u, 1u);
    }
    return 4u;
}

uint32_t uni_extra_flag8_channel16(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t value = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    mode &= 255u;
    if (mode == 1u || mode == 2u) {
        const uint32_t d = mode == 1u ? 0u : 4u;
        hal_mem_write32(destination + 0x28u + d, 0u);
        hal_mem_write32(destination + 0x18u + d, 0u);
        hal_mem_write32(destination + 0x20u + d, 0u);
        hal_mem_write32(destination + 0x40u + d, value);
        hal_mem_write32(destination + 0x34u + d, 0u);
        hal_mem_write8(destination + (mode == 1u ? 0x30u : 0x31u), 8u);
    }
    return 2u;
}

uint32_t uni_extra_shift_right8_channel16(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t value = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    mode &= 255u;
    if (mode == 1u || mode == 2u) {
        const uint32_t d = mode == 1u ? 0u : 4u;
        hal_mem_write32(destination + 0x28u + d, uni_shad(value, 0xfffffff8u));
        hal_mem_write32(destination + 0x18u + d, 0u);
        hal_mem_write32(destination + 0x20u + d, 0u);
        hal_mem_write32(destination + 0x40u + d, 0u);
        hal_mem_write32(destination + 0x34u + d, 0u);
        hal_mem_write8(destination + (mode == 1u ? 0x30u : 0x31u), 1u);
    }
    return 2u;
}

/* Both/all three operands are fetched before any destination store. */
uint32_t uni_extra_flag16_pair16(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t first = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    const uint32_t second = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream + 2u);
    mode &= 255u;
    if (mode == 1u || mode == 2u) {
        const uint32_t d = mode == 1u ? 0u : 4u;
        hal_mem_write32(destination + 0x28u + d, 0u);
        hal_mem_write32(destination + 0x18u + d, first << 8);
        hal_mem_write32(destination + 0x20u + d, 0u);
        hal_mem_write32(destination + 0x40u + d, 0u);
        hal_mem_write32(destination + 0x34u + d, 0u);
        hal_mem_write8(destination + (mode == 1u ? 0x30u : 0x31u), 16u);
        hal_mem_write16(destination + (mode == 1u ? 0x58u : 0x5au), (uint16_t)uni_shad(second, 0xfffffff8u));
        hal_mem_write32(destination + (mode == 1u ? 0x5cu : 0x60u), 0u);
    }
    return 4u;
}

uint32_t uni_extra_flag16_triplet16(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t first = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    const uint32_t second = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream + 2u);
    const uint32_t third = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream + 4u);
    mode &= 255u;
    if (mode == 1u || mode == 2u) {
        const uint32_t d = mode == 1u ? 0u : 4u;
        hal_mem_write32(destination + 0x28u + d, 0u);
        hal_mem_write32(destination + 0x18u + d, first << 8);
        hal_mem_write32(destination + 0x20u + d, second << 4);
        hal_mem_write32(destination + 0x40u + d, 0u);
        hal_mem_write32(destination + 0x34u + d, 0u);
        hal_mem_write8(destination + (mode == 1u ? 0x30u : 0x31u), 16u);
        hal_mem_write16(destination + (mode == 1u ? 0x58u : 0x5au), (uint16_t)uni_shad(third, 0xfffffff8u));
        hal_mem_write32(destination + (mode == 1u ? 0x5cu : 0x60u), 0u);
    }
    return 6u;
}

uint32_t uni_extra_aux_noop(uint32_t stream, uint32_t destination, uint32_t mode)
{
    (void)stream; (void)destination; (void)mode;
    return 0u;
}

/* FLDI1's external store is exact 1.0f bits. The semantic API does not model
 * the original FR3 clobber or FPSCR-dependent FMOV; no register/runtime API. */
uint32_t uni_extra_aux_reset_float1(uint32_t stream, uint32_t destination, uint32_t mode)
{
    (void)stream; mode &= 255u;
    if (mode == 1u || mode == 2u) {
        const uint32_t d = mode == 1u ? 0u : 4u;
        hal_mem_write32(destination + d, 0x3f800000u);
        hal_mem_write32(destination + 8u + d, 0u);
        hal_mem_write32(destination + 16u + d, 0u);
    }
    return 0u;
}

uint32_t uni_extra_aux_pair_scaled4(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t first = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    const uint32_t second = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream + 2u);
    mode &= 255u;
    if (mode == 1u || mode == 2u) {
        const uint32_t d = mode == 1u ? 0u : 4u;
        hal_mem_write32(destination + 8u + d, first << 2);
        hal_mem_write32(destination + 16u + d, second << 2);
    }
    return 4u;
}

/* 0x8C0840FA: do not combine these products into one 64-bit multiplication.
 * Each MUL.L wraps modulo 2^32 before SHLR8/SHLR16 truncates its own result. */
uint32_t uni_extra_multiply_parts(uint32_t value, uint32_t factor)
{
    const uint32_t high = (uint32_t)(int32_t)(int16_t)(value >> 16);
    const uint32_t middle_product = ((value >> 8) & 255u) * factor;
    const uint32_t low_product = (value & 255u) * factor;
    return high * factor + (middle_product >> 8) + (low_product >> 16);
}

/* Nibble 6 semantic memory order. The second operand is read only in active
 * modes and after the preceding stores, so destination/stream overlap matters.
 * Original stack spills/reloads belong to the separate ABI contract. */
uint32_t uni_extra_scaled_pair_relative(uint32_t stream, uint32_t destination, uint32_t mode)
{
    const uint32_t first = (uint32_t)(int32_t)(int16_t)hal_mem_read16(stream);
    const uint32_t channel = mode & 255u;
    if (channel == 1u || channel == 2u) {
        const uint32_t delta = channel == 1u ? 0u : 4u;
        hal_mem_write32(destination + 0x28u + delta, 0u);
        hal_mem_write32(destination + 0x18u + delta, first << 8);
        hal_mem_write32(destination + 0x20u + delta, 0u);
        hal_mem_write32(destination + 0x40u + delta, 0u);
        const uint32_t second = hal_mem_read16(stream + 2u);
        hal_mem_write32(destination + 0x34u + delta, second << 1);
        hal_mem_write8(destination + (channel == 1u ? 0x30u : 0x31u), 2u);
        const uint32_t factor = hal_mem_read32(destination + 0x34u + delta);
        const uint32_t value = hal_mem_read32(destination + 0x18u + delta);
        hal_mem_write32(destination + 0x18u + delta, uni_extra_multiply_parts(value, factor));
    }
    return 4u;
}

/* Register/stack contract of uni_extra_scaled_channel16 (same original body).
 * Keep reloads: destination and operand can alias the saved stack slots.
 * Cycle charges follow the current translated runtime, not hardware timing. */
static uint8_t uni_extra_read8(const UniExtraMemory *memory, uint32_t pc, uint32_t address)
{
    return memory ? (uint8_t)memory->read(memory->context, pc, address, 8u) : hal_mem_read8(address);
}
static uint16_t uni_extra_read16(const UniExtraMemory *memory, uint32_t pc, uint32_t address)
{
    return memory ? (uint16_t)memory->read(memory->context, pc, address, 16u) : hal_mem_read16(address);
}
static uint32_t uni_extra_read32(const UniExtraMemory *memory, uint32_t pc, uint32_t address)
{
    return memory ? (uint32_t)memory->read(memory->context, pc, address, 32u) : hal_mem_read32(address);
}
static void uni_extra_write8(const UniExtraMemory *memory, uint32_t pc, uint32_t address, uint8_t value)
{
    if (memory) memory->write(memory->context, pc, address, value, 8u);
    else hal_mem_write8(address, value);
}
static void uni_extra_write16(const UniExtraMemory *memory, uint32_t pc, uint32_t address, uint16_t value)
{
    if (memory) memory->write(memory->context, pc, address, value, 16u);
    else hal_mem_write16(address, value);
}
static void uni_extra_write32(const UniExtraMemory *memory, uint32_t pc, uint32_t address, uint32_t value)
{
    if (memory) memory->write(memory->context, pc, address, value, 32u);
    else hal_mem_write32(address, value);
}

/* Register/stack contract of original 8c0840fa; instruction-PC memory accesses. */
uint32_t uni_extra_multiply_parts_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c0840fau, regs);
L_8c0840fa:
    // block 0x8c0840fa fp mode pr=? sz=?
    // 0x8c0840fa: add #-20,r15
    regs->r[15] += (uint32_t)((-20));
    // 0x8c0840fc: mov.l r4,@(16,r15)
    uni_extra_write32(memory, 0x8c0840fcu, regs->r[15] + 16u, regs->r[4]);
    // 0x8c0840fe: mov.l r5,@(12,r15)
    uni_extra_write32(memory, 0x8c0840feu, regs->r[15] + 12u, regs->r[5]);
    // 0x8c084100: mov.l @(16,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c084100u, regs->r[15] + 16u);
    // 0x8c084102: shlr16 r3
    regs->r[3] >>= 16;
    // 0x8c084104: exts.w r3,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(regs->r[3])));
    // 0x8c084106: mov.l @(12,r15),r1
    regs->r[1] = uni_extra_read32(memory, 0x8c084106u, regs->r[15] + 12u);
    // 0x8c084108: mul.l r1,r3
    regs->macl = regs->r[3] * regs->r[1];
    // 0x8c08410a: sts macl,r3
    regs->r[3] = regs->macl;
    // 0x8c08410c: mov.l r3,@(8,r15)
    uni_extra_write32(memory, 0x8c08410cu, regs->r[15] + 8u, regs->r[3]);
    // 0x8c08410e: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c08410eu, regs->r[15] + 16u);
    // 0x8c084110: mov #-8,r0
    regs->r[0] = (uint32_t)((-8));
    // 0x8c084112: shad r0,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[0]);
    // 0x8c084114: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c084116: mov.l @(12,r15),r0
    regs->r[0] = uni_extra_read32(memory, 0x8c084116u, regs->r[15] + 12u);
    // 0x8c084118: mul.l r0,r2
    regs->macl = regs->r[2] * regs->r[0];
    // 0x8c08411a: sts macl,r2
    regs->r[2] = regs->macl;
    // 0x8c08411c: mov.l r2,@(4,r15)
    uni_extra_write32(memory, 0x8c08411cu, regs->r[15] + 4u, regs->r[2]);
    // 0x8c08411e: mov.l @(16,r15),r1
    regs->r[1] = uni_extra_read32(memory, 0x8c08411eu, regs->r[15] + 16u);
    // 0x8c084120: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c084122: mov.l @(12,r15),r0
    regs->r[0] = uni_extra_read32(memory, 0x8c084122u, regs->r[15] + 12u);
    // 0x8c084124: mul.l r0,r1
    regs->macl = regs->r[1] * regs->r[0];
    // 0x8c084126: sts macl,r1
    regs->r[1] = regs->macl;
    // 0x8c084128: mov.l r1,@r15
    uni_extra_write32(memory, 0x8c084128u, regs->r[15], regs->r[1]);
    // 0x8c08412a: shlr8 r2
    regs->r[2] >>= 8;
    // 0x8c08412c: shlr16 r1
    regs->r[1] >>= 16;
    // 0x8c08412e: mov r2,r0
    regs->r[0] = regs->r[2];
    // 0x8c084130: add r1,r0
    regs->r[0] += regs->r[1];
    // 0x8c084132: mov.l @(8,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c084132u, regs->r[15] + 8u);
    // 0x8c084134: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c084136: add #20,r15
    regs->r[15] += (uint32_t)(20);
    // 0x8c084138: rts
    regs->cycles += 33;
    {

        // 0x8c08413a: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
}

/* Register/stack contract of original 8c083c20; instruction-PC memory accesses. */
uint32_t uni_extra_scaled_pair_relative_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c083c20u, regs);
L_8c083c20:
    // block 0x8c083c20 fp mode pr=? sz=?
    // 0x8c083c20: mov.l r8,@-r15
    regs->r[15] -= 4; uni_extra_write32(memory, 0x8c083c20u, regs->r[15], regs->r[8]);
    // 0x8c083c22: sts.l pr,@-r15
    regs->r[15] -= 4; uni_extra_write32(memory, 0x8c083c22u, regs->r[15], regs->pr);
    // 0x8c083c24: add #-16,r15
    regs->r[15] += (uint32_t)((-16));
    // 0x8c083c26: mov.l r4,@(12,r15)
    uni_extra_write32(memory, 0x8c083c26u, regs->r[15] + 12u, regs->r[4]);
    // 0x8c083c28: mov.l r5,@(8,r15)
    uni_extra_write32(memory, 0x8c083c28u, regs->r[15] + 8u, regs->r[5]);
    // 0x8c083c2a: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c083c2c: add #7,r3
    regs->r[3] += (uint32_t)(7);
    // 0x8c083c2e: mov.b r6,@r3
    uni_extra_write8(memory, 0x8c083c2eu, regs->r[3], (uint8_t)(regs->r[6]));
    // 0x8c083c30: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083c30u, regs->r[15] + 12u);
    // 0x8c083c32: add #2,r2
    regs->r[2] += (uint32_t)(2);
    // 0x8c083c34: mov.l r2,@(12,r15)
    uni_extra_write32(memory, 0x8c083c34u, regs->r[15] + 12u, regs->r[2]);
    // 0x8c083c36: add #-2,r2
    regs->r[2] += (uint32_t)((-2));
    // 0x8c083c38: mov.w @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083c38u, regs->r[2]))));
    // 0x8c083c3a: mov.l r3,@r15
    uni_extra_write32(memory, 0x8c083c3au, regs->r[15], regs->r[3]);
    // 0x8c083c3c: mov.b @(7,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(uni_extra_read8(memory, 0x8c083c3cu, regs->r[15] + 7u))));
    // 0x8c083c3e: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c083c40: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c083c42: bt 0x8c083c4c
    regs->cycles += 18;
    if (regs->t) { regs->cycles += 1; goto L_8c083c4c; }
L_8c083c44:
    // block 0x8c083c44 fp mode pr=? sz=?
    // 0x8c083c44: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c083c46: bt 0x8c083c94
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c083c94; }
L_8c083c48:
    // block 0x8c083c48 fp mode pr=? sz=?
    // 0x8c083c48: bra 0x8c083cdc
    regs->cycles += 2;
    {
        // 0x8c083c4a: nop (delay slot)
        /* nop */
        goto L_8c083cdc;
    }
L_8c083c4c:
    // block 0x8c083c4c fp mode pr=? sz=?
    // 0x8c083c4c: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083c4cu, regs->r[15] + 8u);
    // 0x8c083c4e: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083c50: mov.l r3,@(40,r2)
    uni_extra_write32(memory, 0x8c083c50u, regs->r[2] + 40u, regs->r[3]);
    // 0x8c083c52: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083c52u, regs->r[15] + 8u);
    // 0x8c083c54: mov.l @r15,r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083c54u, regs->r[15]);
    // 0x8c083c56: shll8 r3
    regs->r[3] <<= 8;
    // 0x8c083c58: mov.l r3,@(24,r2)
    uni_extra_write32(memory, 0x8c083c58u, regs->r[2] + 24u, regs->r[3]);
    // 0x8c083c5a: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083c5au, regs->r[15] + 8u);
    // 0x8c083c5c: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083c5e: mov.l r3,@(32,r2)
    uni_extra_write32(memory, 0x8c083c5eu, regs->r[2] + 32u, regs->r[3]);
    // 0x8c083c60: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083c60u, regs->r[15] + 8u);
    // 0x8c083c62: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083c64: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c083c66: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c083c66u, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c083c68: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083c68u, regs->r[15] + 8u);
    // 0x8c083c6a: mov.l @(12,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083c6au, regs->r[15] + 12u);
    // 0x8c083c6c: mov.w @r3,r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083c6cu, regs->r[3]))));
    // 0x8c083c6e: extu.w r1,r1
    regs->r[1] = regs->r[1] & 0xffffu;
    // 0x8c083c70: shll r1
    regs->t = regs->r[1] >> 31; regs->r[1] <<= 1;
    // 0x8c083c72: mov.l r1,@(52,r2)
    uni_extra_write32(memory, 0x8c083c72u, regs->r[2] + 52u, regs->r[1]);
    // 0x8c083c74: mov.l @(8,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083c74u, regs->r[15] + 8u);
    // 0x8c083c76: mov #2,r2
    regs->r[2] = (uint32_t)(2);
    // 0x8c083c78: mov #48,r0
    regs->r[0] = (uint32_t)(48);
    // 0x8c083c7a: mov.b r2,@(r0,r3)
    uni_extra_write8(memory, 0x8c083c7au, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]));
    // 0x8c083c7c: mov.l @(8,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083c7cu, regs->r[15] + 8u);
    // 0x8c083c7e: mov r3,r8
    regs->r[8] = regs->r[3];
    // 0x8c083c80: add #24,r8
    regs->r[8] += (uint32_t)(24);
    // 0x8c083c82: mov.l @(8,r15),r5
    regs->r[5] = uni_extra_read32(memory, 0x8c083c82u, regs->r[15] + 8u);
    // 0x8c083c84: mov.l @(52,r5),r5
    regs->r[5] = uni_extra_read32(memory, 0x8c083c84u, regs->r[5] + 52u);
    // 0x8c083c86: mov.l @(8,r15),r4
    regs->r[4] = uni_extra_read32(memory, 0x8c083c86u, regs->r[15] + 8u);
    // 0x8c083c88: mov.l @(24,r4),r4
    regs->r[4] = uni_extra_read32(memory, 0x8c083c88u, regs->r[4] + 24u);
    // 0x8c083c8a: bsr 0x8c0840fa
    regs->cycles += 33;
    {
        regs->pr = 0x8c083c8eu;
        // 0x8c083c8c: nop (delay slot)
        /* nop */
        regs->pc = 0x8c083c8au;
        if (calls && calls->invoke_regs) calls->invoke_regs(calls->context, 0x8c0840fau, regs);
        else uni_extra_multiply_parts_regs(regs, calls, memory);
        if (regs->pc != 0x8c083c8eu) return regs->r[0];
    }
L_8c083c8e:;
    // 0x8c083c8e: mov.l r0,@r8
    uni_extra_write32(memory, 0x8c083c8eu, regs->r[8], regs->r[0]);
    // 0x8c083c90: bra 0x8c083cdc
    regs->cycles += 3;
    {
        // 0x8c083c92: nop (delay slot)
        /* nop */
        goto L_8c083cdc;
    }
L_8c083c94:
    // block 0x8c083c94 fp mode pr=? sz=?
    // 0x8c083c94: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083c94u, regs->r[15] + 8u);
    // 0x8c083c96: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083c98: mov.l r3,@(44,r2)
    uni_extra_write32(memory, 0x8c083c98u, regs->r[2] + 44u, regs->r[3]);
    // 0x8c083c9a: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083c9au, regs->r[15] + 8u);
    // 0x8c083c9c: mov.l @r15,r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083c9cu, regs->r[15]);
    // 0x8c083c9e: shll8 r3
    regs->r[3] <<= 8;
    // 0x8c083ca0: mov.l r3,@(28,r2)
    uni_extra_write32(memory, 0x8c083ca0u, regs->r[2] + 28u, regs->r[3]);
    // 0x8c083ca2: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ca2u, regs->r[15] + 8u);
    // 0x8c083ca4: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083ca6: mov.l r3,@(36,r2)
    uni_extra_write32(memory, 0x8c083ca6u, regs->r[2] + 36u, regs->r[3]);
    // 0x8c083ca8: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ca8u, regs->r[15] + 8u);
    // 0x8c083caa: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083cac: mov #68,r0
    regs->r[0] = (uint32_t)(68);
    // 0x8c083cae: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c083caeu, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c083cb0: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083cb0u, regs->r[15] + 8u);
    // 0x8c083cb2: mov.l @(12,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083cb2u, regs->r[15] + 12u);
    // 0x8c083cb4: mov.w @r3,r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083cb4u, regs->r[3]))));
    // 0x8c083cb6: extu.w r1,r1
    regs->r[1] = regs->r[1] & 0xffffu;
    // 0x8c083cb8: shll r1
    regs->t = regs->r[1] >> 31; regs->r[1] <<= 1;
    // 0x8c083cba: mov.l r1,@(56,r2)
    uni_extra_write32(memory, 0x8c083cbau, regs->r[2] + 56u, regs->r[1]);
    // 0x8c083cbc: mov.l @(8,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083cbcu, regs->r[15] + 8u);
    // 0x8c083cbe: mov #2,r2
    regs->r[2] = (uint32_t)(2);
    // 0x8c083cc0: mov #49,r0
    regs->r[0] = (uint32_t)(49);
    // 0x8c083cc2: mov.b r2,@(r0,r3)
    uni_extra_write8(memory, 0x8c083cc2u, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]));
    // 0x8c083cc4: mov.l @(8,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083cc4u, regs->r[15] + 8u);
    // 0x8c083cc6: mov r3,r8
    regs->r[8] = regs->r[3];
    // 0x8c083cc8: add #28,r8
    regs->r[8] += (uint32_t)(28);
    // 0x8c083cca: mov.l @(8,r15),r5
    regs->r[5] = uni_extra_read32(memory, 0x8c083ccau, regs->r[15] + 8u);
    // 0x8c083ccc: mov.l @(56,r5),r5
    regs->r[5] = uni_extra_read32(memory, 0x8c083cccu, regs->r[5] + 56u);
    // 0x8c083cce: mov.l @(8,r15),r4
    regs->r[4] = uni_extra_read32(memory, 0x8c083cceu, regs->r[15] + 8u);
    // 0x8c083cd0: mov.l @(28,r4),r4
    regs->r[4] = uni_extra_read32(memory, 0x8c083cd0u, regs->r[4] + 28u);
    // 0x8c083cd2: bsr 0x8c0840fa
    regs->cycles += 33;
    {
        regs->pr = 0x8c083cd6u;
        // 0x8c083cd4: nop (delay slot)
        /* nop */
        regs->pc = 0x8c083cd2u;
        if (calls && calls->invoke_regs) calls->invoke_regs(calls->context, 0x8c0840fau, regs);
        else uni_extra_multiply_parts_regs(regs, calls, memory);
        if (regs->pc != 0x8c083cd6u) return regs->r[0];
    }
L_8c083cd6:;
    // 0x8c083cd6: mov.l r0,@r8
    uni_extra_write32(memory, 0x8c083cd6u, regs->r[8], regs->r[0]);
    // 0x8c083cd8: bra 0x8c083cdc
    regs->cycles += 3;
    {
        // 0x8c083cda: nop (delay slot)
        /* nop */
        goto L_8c083cdc;
    }
L_8c083cdc:
    // block 0x8c083cdc fp mode pr=? sz=?
    // 0x8c083cdc: mov #4,r0
    regs->r[0] = (uint32_t)(4);
    // 0x8c083cde: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c083ce0: lds.l @r15+,pr
    regs->pr = uni_extra_read32(memory, 0x8c083ce0u, regs->r[15]); regs->r[15] += 4;
    // 0x8c083ce2: mov.l @r15+,r8
    regs->r[8] = uni_extra_read32(memory, 0x8c083ce2u, regs->r[15]); regs->r[15] += 4;
    // 0x8c083ce4: rts
    regs->cycles += 6;
    {

        // 0x8c083ce6: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
}

/* Original low-table entry 8c083d80, integer register/stack contract. */
uint32_t uni_extra_flag8_channel16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c083d80u, regs);
L_8c083d80:
    // block 0x8c083d80 fp mode pr=? sz=?
    // 0x8c083d80: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c083d82: mov.l r4,@(8,r15)
    uni_extra_write32(memory, 0x8c083d82u, regs->r[15] + 8u, regs->r[4]);
    // 0x8c083d84: mov.l r5,@(4,r15)
    uni_extra_write32(memory, 0x8c083d84u, regs->r[15] + 4u, regs->r[5]);
    // 0x8c083d86: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c083d88: add #3,r3
    regs->r[3] += (uint32_t)(3);
    // 0x8c083d8a: mov.b r6,@r3
    uni_extra_write8(memory, 0x8c083d8au, regs->r[3], (uint8_t)(regs->r[6]));
    // 0x8c083d8c: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083d8cu, regs->r[15] + 8u);
    // 0x8c083d8e: add #2,r2
    regs->r[2] += (uint32_t)(2);
    // 0x8c083d90: mov.l r2,@(8,r15)
    uni_extra_write32(memory, 0x8c083d90u, regs->r[15] + 8u, regs->r[2]);
    // 0x8c083d92: add #-2,r2
    regs->r[2] += (uint32_t)((-2));
    // 0x8c083d94: mov.w @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083d94u, regs->r[2]))));
    // 0x8c083d96: mov.w r3,@r15
    uni_extra_write16(memory, 0x8c083d96u, regs->r[15], (uint16_t)(regs->r[3]));
    // 0x8c083d98: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(uni_extra_read8(memory, 0x8c083d98u, regs->r[15] + 3u))));
    // 0x8c083d9a: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c083d9c: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c083d9e: bt 0x8c083da8
    regs->cycles += 16;
    if (regs->t) { regs->cycles += 1; goto L_8c083da8; }
L_8c083da0:
    // block 0x8c083da0 fp mode pr=? sz=?
    // 0x8c083da0: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c083da2: bt 0x8c083dd4
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c083dd4; }
L_8c083da4:
    // block 0x8c083da4 fp mode pr=? sz=?
    // 0x8c083da4: bra 0x8c083e00
    regs->cycles += 2;
    {
        // 0x8c083da6: nop (delay slot)
        /* nop */
        goto L_8c083e00;
    }
L_8c083da8:
    // block 0x8c083da8 fp mode pr=? sz=?
    // 0x8c083da8: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083da8u, regs->r[15] + 4u);
    // 0x8c083daa: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083dac: mov.l r2,@(40,r3)
    uni_extra_write32(memory, 0x8c083dacu, regs->r[3] + 40u, regs->r[2]);
    // 0x8c083dae: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083daeu, regs->r[15] + 4u);
    // 0x8c083db0: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083db2: mov.l r2,@(24,r3)
    uni_extra_write32(memory, 0x8c083db2u, regs->r[3] + 24u, regs->r[2]);
    // 0x8c083db4: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083db4u, regs->r[15] + 4u);
    // 0x8c083db6: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083db8: mov.l r2,@(32,r3)
    uni_extra_write32(memory, 0x8c083db8u, regs->r[3] + 32u, regs->r[2]);
    // 0x8c083dba: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083dbau, regs->r[15] + 4u);
    // 0x8c083dbc: mov.w @r15,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083dbcu, regs->r[15]))));
    // 0x8c083dbe: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c083dc0: mov.l r2,@(r0,r3)
    uni_extra_write32(memory, 0x8c083dc0u, regs->r[3] + regs->r[0], regs->r[2]);
    // 0x8c083dc2: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083dc2u, regs->r[15] + 4u);
    // 0x8c083dc4: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083dc6: mov.l r2,@(52,r3)
    uni_extra_write32(memory, 0x8c083dc6u, regs->r[3] + 52u, regs->r[2]);
    // 0x8c083dc8: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083dc8u, regs->r[15] + 4u);
    // 0x8c083dca: mov #8,r2
    regs->r[2] = (uint32_t)(8);
    // 0x8c083dcc: mov #48,r0
    regs->r[0] = (uint32_t)(48);
    // 0x8c083dce: mov.b r2,@(r0,r3)
    uni_extra_write8(memory, 0x8c083dceu, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]));
    // 0x8c083dd0: bra 0x8c083e00
    regs->cycles += 22;
    {
        // 0x8c083dd2: nop (delay slot)
        /* nop */
        goto L_8c083e00;
    }
L_8c083dd4:
    // block 0x8c083dd4 fp mode pr=? sz=?
    // 0x8c083dd4: mov.l @(4,r15),r1
    regs->r[1] = uni_extra_read32(memory, 0x8c083dd4u, regs->r[15] + 4u);
    // 0x8c083dd6: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083dd8: mov.l r3,@(44,r1)
    uni_extra_write32(memory, 0x8c083dd8u, regs->r[1] + 44u, regs->r[3]);
    // 0x8c083dda: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ddau, regs->r[15] + 4u);
    // 0x8c083ddc: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083dde: mov.l r3,@(28,r2)
    uni_extra_write32(memory, 0x8c083ddeu, regs->r[2] + 28u, regs->r[3]);
    // 0x8c083de0: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083de0u, regs->r[15] + 4u);
    // 0x8c083de2: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083de4: mov.l r3,@(36,r2)
    uni_extra_write32(memory, 0x8c083de4u, regs->r[2] + 36u, regs->r[3]);
    // 0x8c083de6: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083de6u, regs->r[15] + 4u);
    // 0x8c083de8: mov.w @r15,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083de8u, regs->r[15]))));
    // 0x8c083dea: mov #68,r0
    regs->r[0] = (uint32_t)(68);
    // 0x8c083dec: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c083decu, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c083dee: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083deeu, regs->r[15] + 4u);
    // 0x8c083df0: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083df2: mov.l r3,@(56,r2)
    uni_extra_write32(memory, 0x8c083df2u, regs->r[2] + 56u, regs->r[3]);
    // 0x8c083df4: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083df4u, regs->r[15] + 4u);
    // 0x8c083df6: mov #8,r3
    regs->r[3] = (uint32_t)(8);
    // 0x8c083df8: mov #49,r0
    regs->r[0] = (uint32_t)(49);
    // 0x8c083dfa: mov.b r3,@(r0,r2)
    uni_extra_write8(memory, 0x8c083dfau, regs->r[2] + regs->r[0], (uint8_t)(regs->r[3]));
    // 0x8c083dfc: bra 0x8c083e00
    regs->cycles += 22;
    {
        // 0x8c083dfe: nop (delay slot)
        /* nop */
        goto L_8c083e00;
    }
L_8c083e00:
    // block 0x8c083e00 fp mode pr=? sz=?
    // 0x8c083e00: mov #2,r0
    regs->r[0] = (uint32_t)(2);
    // 0x8c083e02: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c083e04: rts
    regs->cycles += 4;
    {

        // 0x8c083e06: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
}

/* Original low-table entry 8c083e0e, integer register/stack contract. */
uint32_t uni_extra_shift_right8_channel16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c083e0eu, regs);
L_8c083e0e:
    // block 0x8c083e0e fp mode pr=? sz=?
    // 0x8c083e0e: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c083e10: mov.l r4,@(8,r15)
    uni_extra_write32(memory, 0x8c083e10u, regs->r[15] + 8u, regs->r[4]);
    // 0x8c083e12: mov.l r5,@(4,r15)
    uni_extra_write32(memory, 0x8c083e12u, regs->r[15] + 4u, regs->r[5]);
    // 0x8c083e14: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c083e16: add #3,r3
    regs->r[3] += (uint32_t)(3);
    // 0x8c083e18: mov.b r6,@r3
    uni_extra_write8(memory, 0x8c083e18u, regs->r[3], (uint8_t)(regs->r[6]));
    // 0x8c083e1a: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083e1au, regs->r[15] + 8u);
    // 0x8c083e1c: add #2,r2
    regs->r[2] += (uint32_t)(2);
    // 0x8c083e1e: mov.l r2,@(8,r15)
    uni_extra_write32(memory, 0x8c083e1eu, regs->r[15] + 8u, regs->r[2]);
    // 0x8c083e20: add #-2,r2
    regs->r[2] += (uint32_t)((-2));
    // 0x8c083e22: mov.w @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083e22u, regs->r[2]))));
    // 0x8c083e24: mov.w r3,@r15
    uni_extra_write16(memory, 0x8c083e24u, regs->r[15], (uint16_t)(regs->r[3]));
    // 0x8c083e26: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(uni_extra_read8(memory, 0x8c083e26u, regs->r[15] + 3u))));
    // 0x8c083e28: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c083e2a: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c083e2c: bt 0x8c083e36
    regs->cycles += 16;
    if (regs->t) { regs->cycles += 1; goto L_8c083e36; }
L_8c083e2e:
    // block 0x8c083e2e fp mode pr=? sz=?
    // 0x8c083e2e: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c083e30: bt 0x8c083e66
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c083e66; }
L_8c083e32:
    // block 0x8c083e32 fp mode pr=? sz=?
    // 0x8c083e32: bra 0x8c083e96
    regs->cycles += 2;
    {
        // 0x8c083e34: nop (delay slot)
        /* nop */
        goto L_8c083e96;
    }
L_8c083e36:
    // block 0x8c083e36 fp mode pr=? sz=?
    // 0x8c083e36: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083e36u, regs->r[15] + 4u);
    // 0x8c083e38: mov.w @r15,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083e38u, regs->r[15]))));
    // 0x8c083e3a: mov #-8,r1
    regs->r[1] = (uint32_t)((-8));
    // 0x8c083e3c: shad r1,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[1]);
    // 0x8c083e3e: mov.l r2,@(40,r3)
    uni_extra_write32(memory, 0x8c083e3eu, regs->r[3] + 40u, regs->r[2]);
    // 0x8c083e40: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083e40u, regs->r[15] + 4u);
    // 0x8c083e42: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083e44: mov.l r2,@(24,r3)
    uni_extra_write32(memory, 0x8c083e44u, regs->r[3] + 24u, regs->r[2]);
    // 0x8c083e46: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083e46u, regs->r[15] + 4u);
    // 0x8c083e48: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083e4a: mov.l r2,@(32,r3)
    uni_extra_write32(memory, 0x8c083e4au, regs->r[3] + 32u, regs->r[2]);
    // 0x8c083e4c: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083e4cu, regs->r[15] + 4u);
    // 0x8c083e4e: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083e50: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c083e52: mov.l r2,@(r0,r3)
    uni_extra_write32(memory, 0x8c083e52u, regs->r[3] + regs->r[0], regs->r[2]);
    // 0x8c083e54: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083e54u, regs->r[15] + 4u);
    // 0x8c083e56: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083e58: mov.l r2,@(52,r3)
    uni_extra_write32(memory, 0x8c083e58u, regs->r[3] + 52u, regs->r[2]);
    // 0x8c083e5a: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083e5au, regs->r[15] + 4u);
    // 0x8c083e5c: mov #1,r2
    regs->r[2] = (uint32_t)(1);
    // 0x8c083e5e: mov #48,r0
    regs->r[0] = (uint32_t)(48);
    // 0x8c083e60: mov.b r2,@(r0,r3)
    uni_extra_write8(memory, 0x8c083e60u, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]));
    // 0x8c083e62: bra 0x8c083e96
    regs->cycles += 24;
    {
        // 0x8c083e64: nop (delay slot)
        /* nop */
        goto L_8c083e96;
    }
L_8c083e66:
    // block 0x8c083e66 fp mode pr=? sz=?
    // 0x8c083e66: mov.l @(4,r15),r1
    regs->r[1] = uni_extra_read32(memory, 0x8c083e66u, regs->r[15] + 4u);
    // 0x8c083e68: mov.w @r15,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083e68u, regs->r[15]))));
    // 0x8c083e6a: mov #-8,r2
    regs->r[2] = (uint32_t)((-8));
    // 0x8c083e6c: shad r2,r3
    regs->r[3] = uni_shad(regs->r[3], regs->r[2]);
    // 0x8c083e6e: mov.l r3,@(44,r1)
    uni_extra_write32(memory, 0x8c083e6eu, regs->r[1] + 44u, regs->r[3]);
    // 0x8c083e70: mov.l @(4,r15),r1
    regs->r[1] = uni_extra_read32(memory, 0x8c083e70u, regs->r[15] + 4u);
    // 0x8c083e72: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083e74: mov.l r3,@(28,r1)
    uni_extra_write32(memory, 0x8c083e74u, regs->r[1] + 28u, regs->r[3]);
    // 0x8c083e76: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083e76u, regs->r[15] + 4u);
    // 0x8c083e78: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083e7a: mov.l r3,@(36,r2)
    uni_extra_write32(memory, 0x8c083e7au, regs->r[2] + 36u, regs->r[3]);
    // 0x8c083e7c: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083e7cu, regs->r[15] + 4u);
    // 0x8c083e7e: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083e80: mov #68,r0
    regs->r[0] = (uint32_t)(68);
    // 0x8c083e82: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c083e82u, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c083e84: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083e84u, regs->r[15] + 4u);
    // 0x8c083e86: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083e88: mov.l r3,@(56,r2)
    uni_extra_write32(memory, 0x8c083e88u, regs->r[2] + 56u, regs->r[3]);
    // 0x8c083e8a: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083e8au, regs->r[15] + 4u);
    // 0x8c083e8c: mov #1,r3
    regs->r[3] = (uint32_t)(1);
    // 0x8c083e8e: mov #49,r0
    regs->r[0] = (uint32_t)(49);
    // 0x8c083e90: mov.b r3,@(r0,r2)
    uni_extra_write8(memory, 0x8c083e90u, regs->r[2] + regs->r[0], (uint8_t)(regs->r[3]));
    // 0x8c083e92: bra 0x8c083e96
    regs->cycles += 24;
    {
        // 0x8c083e94: nop (delay slot)
        /* nop */
        goto L_8c083e96;
    }
L_8c083e96:
    // block 0x8c083e96 fp mode pr=? sz=?
    // 0x8c083e96: mov #2,r0
    regs->r[0] = (uint32_t)(2);
    // 0x8c083e98: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c083e9a: rts
    regs->cycles += 4;
    {

        // 0x8c083e9c: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
}

/* Original low-table entry 8c083ea4, integer register/stack contract. */
uint32_t uni_extra_flag16_pair16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c083ea4u, regs);
L_8c083ea4:
    // block 0x8c083ea4 fp mode pr=? sz=?
    // 0x8c083ea4: add #-20,r15
    regs->r[15] += (uint32_t)((-20));
    // 0x8c083ea6: mov.l r4,@(16,r15)
    uni_extra_write32(memory, 0x8c083ea6u, regs->r[15] + 16u, regs->r[4]);
    // 0x8c083ea8: mov.l r5,@(12,r15)
    uni_extra_write32(memory, 0x8c083ea8u, regs->r[15] + 12u, regs->r[5]);
    // 0x8c083eaa: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c083eac: add #11,r3
    regs->r[3] += (uint32_t)(11);
    // 0x8c083eae: mov.b r6,@r3
    uni_extra_write8(memory, 0x8c083eaeu, regs->r[3], (uint8_t)(regs->r[6]));
    // 0x8c083eb0: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083eb0u, regs->r[15] + 16u);
    // 0x8c083eb2: add #2,r2
    regs->r[2] += (uint32_t)(2);
    // 0x8c083eb4: mov.l r2,@(16,r15)
    uni_extra_write32(memory, 0x8c083eb4u, regs->r[15] + 16u, regs->r[2]);
    // 0x8c083eb6: add #-2,r2
    regs->r[2] += (uint32_t)((-2));
    // 0x8c083eb8: mov.w @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083eb8u, regs->r[2]))));
    // 0x8c083eba: mov.l r3,@(4,r15)
    uni_extra_write32(memory, 0x8c083ebau, regs->r[15] + 4u, regs->r[3]);
    // 0x8c083ebc: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ebcu, regs->r[15] + 16u);
    // 0x8c083ebe: mov.w @r2,r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083ebeu, regs->r[2]))));
    // 0x8c083ec0: mov.l r1,@r15
    uni_extra_write32(memory, 0x8c083ec0u, regs->r[15], regs->r[1]);
    // 0x8c083ec2: mov.b @(11,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(uni_extra_read8(memory, 0x8c083ec2u, regs->r[15] + 11u))));
    // 0x8c083ec4: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c083ec6: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c083ec8: bt 0x8c083ed2
    regs->cycles += 19;
    if (regs->t) { regs->cycles += 1; goto L_8c083ed2; }
L_8c083eca:
    // block 0x8c083eca fp mode pr=? sz=?
    // 0x8c083eca: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c083ecc: bt 0x8c083f14
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c083f14; }
L_8c083ece:
    // block 0x8c083ece fp mode pr=? sz=?
    // 0x8c083ece: bra 0x8c083f56
    regs->cycles += 2;
    {
        // 0x8c083ed0: nop (delay slot)
        /* nop */
        goto L_8c083f56;
    }
L_8c083ed2:
    // block 0x8c083ed2 fp mode pr=? sz=?
    // 0x8c083ed2: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ed2u, regs->r[15] + 12u);
    // 0x8c083ed4: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083ed6: mov.l r3,@(40,r2)
    uni_extra_write32(memory, 0x8c083ed6u, regs->r[2] + 40u, regs->r[3]);
    // 0x8c083ed8: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ed8u, regs->r[15] + 12u);
    // 0x8c083eda: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083edau, regs->r[15] + 4u);
    // 0x8c083edc: shll8 r3
    regs->r[3] <<= 8;
    // 0x8c083ede: mov.l r3,@(24,r2)
    uni_extra_write32(memory, 0x8c083edeu, regs->r[2] + 24u, regs->r[3]);
    // 0x8c083ee0: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ee0u, regs->r[15] + 12u);
    // 0x8c083ee2: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083ee4: mov.l r3,@(32,r2)
    uni_extra_write32(memory, 0x8c083ee4u, regs->r[2] + 32u, regs->r[3]);
    // 0x8c083ee6: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ee6u, regs->r[15] + 12u);
    // 0x8c083ee8: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083eea: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c083eec: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c083eecu, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c083eee: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083eeeu, regs->r[15] + 12u);
    // 0x8c083ef0: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083ef2: mov.l r3,@(52,r2)
    uni_extra_write32(memory, 0x8c083ef2u, regs->r[2] + 52u, regs->r[3]);
    // 0x8c083ef4: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ef4u, regs->r[15] + 12u);
    // 0x8c083ef6: mov #16,r3
    regs->r[3] = (uint32_t)(16);
    // 0x8c083ef8: mov #48,r0
    regs->r[0] = (uint32_t)(48);
    // 0x8c083efa: mov.b r3,@(r0,r2)
    uni_extra_write8(memory, 0x8c083efau, regs->r[2] + regs->r[0], (uint8_t)(regs->r[3]));
    // 0x8c083efc: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083efcu, regs->r[15] + 12u);
    // 0x8c083efe: mov.l @r15,r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083efeu, regs->r[15]);
    // 0x8c083f00: mov #-8,r1
    regs->r[1] = (uint32_t)((-8));
    // 0x8c083f02: shad r1,r3
    regs->r[3] = uni_shad(regs->r[3], regs->r[1]);
    // 0x8c083f04: mov #88,r0
    regs->r[0] = (uint32_t)(88);
    // 0x8c083f06: mov.w r3,@(r0,r2)
    uni_extra_write16(memory, 0x8c083f06u, regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c083f08: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f08u, regs->r[15] + 12u);
    // 0x8c083f0a: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083f0c: mov #92,r0
    regs->r[0] = (uint32_t)(92);
    // 0x8c083f0e: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c083f0eu, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c083f10: bra 0x8c083f56
    regs->cycles += 33;
    {
        // 0x8c083f12: nop (delay slot)
        /* nop */
        goto L_8c083f56;
    }
L_8c083f14:
    // block 0x8c083f14 fp mode pr=? sz=?
    // 0x8c083f14: mov.l @(12,r15),r1
    regs->r[1] = uni_extra_read32(memory, 0x8c083f14u, regs->r[15] + 12u);
    // 0x8c083f16: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083f18: mov.l r3,@(44,r1)
    uni_extra_write32(memory, 0x8c083f18u, regs->r[1] + 44u, regs->r[3]);
    // 0x8c083f1a: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f1au, regs->r[15] + 12u);
    // 0x8c083f1c: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083f1cu, regs->r[15] + 4u);
    // 0x8c083f1e: shll8 r3
    regs->r[3] <<= 8;
    // 0x8c083f20: mov.l r3,@(28,r2)
    uni_extra_write32(memory, 0x8c083f20u, regs->r[2] + 28u, regs->r[3]);
    // 0x8c083f22: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f22u, regs->r[15] + 12u);
    // 0x8c083f24: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083f26: mov.l r3,@(36,r2)
    uni_extra_write32(memory, 0x8c083f26u, regs->r[2] + 36u, regs->r[3]);
    // 0x8c083f28: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f28u, regs->r[15] + 12u);
    // 0x8c083f2a: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083f2c: mov #68,r0
    regs->r[0] = (uint32_t)(68);
    // 0x8c083f2e: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c083f2eu, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c083f30: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f30u, regs->r[15] + 12u);
    // 0x8c083f32: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083f34: mov.l r3,@(56,r2)
    uni_extra_write32(memory, 0x8c083f34u, regs->r[2] + 56u, regs->r[3]);
    // 0x8c083f36: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f36u, regs->r[15] + 12u);
    // 0x8c083f38: mov #16,r3
    regs->r[3] = (uint32_t)(16);
    // 0x8c083f3a: mov #49,r0
    regs->r[0] = (uint32_t)(49);
    // 0x8c083f3c: mov.b r3,@(r0,r2)
    uni_extra_write8(memory, 0x8c083f3cu, regs->r[2] + regs->r[0], (uint8_t)(regs->r[3]));
    // 0x8c083f3e: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f3eu, regs->r[15] + 12u);
    // 0x8c083f40: mov.l @r15,r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083f40u, regs->r[15]);
    // 0x8c083f42: mov #-8,r1
    regs->r[1] = (uint32_t)((-8));
    // 0x8c083f44: shad r1,r3
    regs->r[3] = uni_shad(regs->r[3], regs->r[1]);
    // 0x8c083f46: mov #90,r0
    regs->r[0] = (uint32_t)(90);
    // 0x8c083f48: mov.w r3,@(r0,r2)
    uni_extra_write16(memory, 0x8c083f48u, regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c083f4a: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f4au, regs->r[15] + 12u);
    // 0x8c083f4c: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083f4e: mov #96,r0
    regs->r[0] = (uint32_t)(96);
    // 0x8c083f50: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c083f50u, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c083f52: bra 0x8c083f56
    regs->cycles += 33;
    {
        // 0x8c083f54: nop (delay slot)
        /* nop */
        goto L_8c083f56;
    }
L_8c083f56:
    // block 0x8c083f56 fp mode pr=? sz=?
    // 0x8c083f56: mov #4,r0
    regs->r[0] = (uint32_t)(4);
    // 0x8c083f58: add #20,r15
    regs->r[15] += (uint32_t)(20);
    // 0x8c083f5a: rts
    regs->cycles += 4;
    {

        // 0x8c083f5c: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
}

/* Original low-table entry 8c083f64, integer register/stack contract. */
uint32_t uni_extra_flag16_triplet16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c083f64u, regs);
L_8c083f64:
    // block 0x8c083f64 fp mode pr=? sz=?
    // 0x8c083f64: add #-24,r15
    regs->r[15] += (uint32_t)((-24));
    // 0x8c083f66: mov.l r4,@(20,r15)
    uni_extra_write32(memory, 0x8c083f66u, regs->r[15] + 20u, regs->r[4]);
    // 0x8c083f68: mov.l r5,@(16,r15)
    uni_extra_write32(memory, 0x8c083f68u, regs->r[15] + 16u, regs->r[5]);
    // 0x8c083f6a: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c083f6c: add #15,r3
    regs->r[3] += (uint32_t)(15);
    // 0x8c083f6e: mov.b r6,@r3
    uni_extra_write8(memory, 0x8c083f6eu, regs->r[3], (uint8_t)(regs->r[6]));
    // 0x8c083f70: mov.l @(20,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f70u, regs->r[15] + 20u);
    // 0x8c083f72: add #2,r2
    regs->r[2] += (uint32_t)(2);
    // 0x8c083f74: mov.l r2,@(20,r15)
    uni_extra_write32(memory, 0x8c083f74u, regs->r[15] + 20u, regs->r[2]);
    // 0x8c083f76: add #-2,r2
    regs->r[2] += (uint32_t)((-2));
    // 0x8c083f78: mov.w @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083f78u, regs->r[2]))));
    // 0x8c083f7a: mov.l r3,@(8,r15)
    uni_extra_write32(memory, 0x8c083f7au, regs->r[15] + 8u, regs->r[3]);
    // 0x8c083f7c: mov.l @(20,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f7cu, regs->r[15] + 20u);
    // 0x8c083f7e: add #2,r2
    regs->r[2] += (uint32_t)(2);
    // 0x8c083f80: mov.l r2,@(20,r15)
    uni_extra_write32(memory, 0x8c083f80u, regs->r[15] + 20u, regs->r[2]);
    // 0x8c083f82: add #-2,r2
    regs->r[2] += (uint32_t)((-2));
    // 0x8c083f84: mov.w @r2,r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083f84u, regs->r[2]))));
    // 0x8c083f86: mov.l r1,@(4,r15)
    uni_extra_write32(memory, 0x8c083f86u, regs->r[15] + 4u, regs->r[1]);
    // 0x8c083f88: mov.l @(20,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083f88u, regs->r[15] + 20u);
    // 0x8c083f8a: mov.w @r2,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c083f8au, regs->r[2]))));
    // 0x8c083f8c: mov.l r2,@r15
    uni_extra_write32(memory, 0x8c083f8cu, regs->r[15], regs->r[2]);
    // 0x8c083f8e: mov.b @(15,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(uni_extra_read8(memory, 0x8c083f8eu, regs->r[15] + 15u))));
    // 0x8c083f90: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c083f92: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c083f94: bt 0x8c083f9e
    regs->cycles += 25;
    if (regs->t) { regs->cycles += 1; goto L_8c083f9e; }
L_8c083f96:
    // block 0x8c083f96 fp mode pr=? sz=?
    // 0x8c083f96: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c083f98: bt 0x8c083fe4
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c083fe4; }
L_8c083f9a:
    // block 0x8c083f9a fp mode pr=? sz=?
    // 0x8c083f9a: bra 0x8c08402a
    regs->cycles += 2;
    {
        // 0x8c083f9c: nop (delay slot)
        /* nop */
        goto L_8c08402a;
    }
L_8c083f9e:
    // block 0x8c083f9e fp mode pr=? sz=?
    // 0x8c083f9e: mov.l @(16,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083f9eu, regs->r[15] + 16u);
    // 0x8c083fa0: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083fa2: mov.l r2,@(40,r3)
    uni_extra_write32(memory, 0x8c083fa2u, regs->r[3] + 40u, regs->r[2]);
    // 0x8c083fa4: mov.l @(16,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083fa4u, regs->r[15] + 16u);
    // 0x8c083fa6: mov.l @(8,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083fa6u, regs->r[15] + 8u);
    // 0x8c083fa8: shll8 r2
    regs->r[2] <<= 8;
    // 0x8c083faa: mov.l r2,@(24,r3)
    uni_extra_write32(memory, 0x8c083faau, regs->r[3] + 24u, regs->r[2]);
    // 0x8c083fac: mov.l @(16,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083facu, regs->r[15] + 16u);
    // 0x8c083fae: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083faeu, regs->r[15] + 4u);
    // 0x8c083fb0: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c083fb2: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c083fb4: mov.l r2,@(32,r3)
    uni_extra_write32(memory, 0x8c083fb4u, regs->r[3] + 32u, regs->r[2]);
    // 0x8c083fb6: mov.l @(16,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083fb6u, regs->r[15] + 16u);
    // 0x8c083fb8: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083fba: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c083fbc: mov.l r2,@(r0,r3)
    uni_extra_write32(memory, 0x8c083fbcu, regs->r[3] + regs->r[0], regs->r[2]);
    // 0x8c083fbe: mov.l @(16,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083fbeu, regs->r[15] + 16u);
    // 0x8c083fc0: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083fc2: mov.l r2,@(52,r3)
    uni_extra_write32(memory, 0x8c083fc2u, regs->r[3] + 52u, regs->r[2]);
    // 0x8c083fc4: mov.l @(16,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083fc4u, regs->r[15] + 16u);
    // 0x8c083fc6: mov #16,r2
    regs->r[2] = (uint32_t)(16);
    // 0x8c083fc8: mov #48,r0
    regs->r[0] = (uint32_t)(48);
    // 0x8c083fca: mov.b r2,@(r0,r3)
    uni_extra_write8(memory, 0x8c083fcau, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]));
    // 0x8c083fcc: mov.l @(16,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083fccu, regs->r[15] + 16u);
    // 0x8c083fce: mov.l @r15,r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083fceu, regs->r[15]);
    // 0x8c083fd0: mov #-8,r1
    regs->r[1] = (uint32_t)((-8));
    // 0x8c083fd2: shad r1,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[1]);
    // 0x8c083fd4: mov #88,r0
    regs->r[0] = (uint32_t)(88);
    // 0x8c083fd6: mov.w r2,@(r0,r3)
    uni_extra_write16(memory, 0x8c083fd6u, regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c083fd8: mov.l @(16,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083fd8u, regs->r[15] + 16u);
    // 0x8c083fda: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c083fdc: mov #92,r0
    regs->r[0] = (uint32_t)(92);
    // 0x8c083fde: mov.l r2,@(r0,r3)
    uni_extra_write32(memory, 0x8c083fdeu, regs->r[3] + regs->r[0], regs->r[2]);
    // 0x8c083fe0: bra 0x8c08402a
    regs->cycles += 35;
    {
        // 0x8c083fe2: nop (delay slot)
        /* nop */
        goto L_8c08402a;
    }
L_8c083fe4:
    // block 0x8c083fe4 fp mode pr=? sz=?
    // 0x8c083fe4: mov.l @(16,r15),r1
    regs->r[1] = uni_extra_read32(memory, 0x8c083fe4u, regs->r[15] + 16u);
    // 0x8c083fe6: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c083fe8: mov.l r3,@(44,r1)
    uni_extra_write32(memory, 0x8c083fe8u, regs->r[1] + 44u, regs->r[3]);
    // 0x8c083fea: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083feau, regs->r[15] + 16u);
    // 0x8c083fec: mov.l @(8,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083fecu, regs->r[15] + 8u);
    // 0x8c083fee: shll8 r3
    regs->r[3] <<= 8;
    // 0x8c083ff0: mov.l r3,@(28,r2)
    uni_extra_write32(memory, 0x8c083ff0u, regs->r[2] + 28u, regs->r[3]);
    // 0x8c083ff2: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ff2u, regs->r[15] + 16u);
    // 0x8c083ff4: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c083ff4u, regs->r[15] + 4u);
    // 0x8c083ff6: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c083ff8: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c083ffa: mov.l r3,@(36,r2)
    uni_extra_write32(memory, 0x8c083ffau, regs->r[2] + 36u, regs->r[3]);
    // 0x8c083ffc: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c083ffcu, regs->r[15] + 16u);
    // 0x8c083ffe: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c084000: mov #68,r0
    regs->r[0] = (uint32_t)(68);
    // 0x8c084002: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c084002u, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c084004: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c084004u, regs->r[15] + 16u);
    // 0x8c084006: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c084008: mov.l r3,@(56,r2)
    uni_extra_write32(memory, 0x8c084008u, regs->r[2] + 56u, regs->r[3]);
    // 0x8c08400a: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c08400au, regs->r[15] + 16u);
    // 0x8c08400c: mov #16,r3
    regs->r[3] = (uint32_t)(16);
    // 0x8c08400e: mov #49,r0
    regs->r[0] = (uint32_t)(49);
    // 0x8c084010: mov.b r3,@(r0,r2)
    uni_extra_write8(memory, 0x8c084010u, regs->r[2] + regs->r[0], (uint8_t)(regs->r[3]));
    // 0x8c084012: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c084012u, regs->r[15] + 16u);
    // 0x8c084014: mov.l @r15,r3
    regs->r[3] = uni_extra_read32(memory, 0x8c084014u, regs->r[15]);
    // 0x8c084016: mov #-8,r1
    regs->r[1] = (uint32_t)((-8));
    // 0x8c084018: shad r1,r3
    regs->r[3] = uni_shad(regs->r[3], regs->r[1]);
    // 0x8c08401a: mov #90,r0
    regs->r[0] = (uint32_t)(90);
    // 0x8c08401c: mov.w r3,@(r0,r2)
    uni_extra_write16(memory, 0x8c08401cu, regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c08401e: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c08401eu, regs->r[15] + 16u);
    // 0x8c084020: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c084022: mov #96,r0
    regs->r[0] = (uint32_t)(96);
    // 0x8c084024: mov.l r3,@(r0,r2)
    uni_extra_write32(memory, 0x8c084024u, regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c084026: bra 0x8c08402a
    regs->cycles += 35;
    {
        // 0x8c084028: nop (delay slot)
        /* nop */
        goto L_8c08402a;
    }
L_8c08402a:
    // block 0x8c08402a fp mode pr=? sz=?
    // 0x8c08402a: mov #6,r0
    regs->r[0] = (uint32_t)(6);
    // 0x8c08402c: add #24,r15
    regs->r[15] += (uint32_t)(24);
    // 0x8c08402e: rts
    regs->cycles += 4;
    {

        // 0x8c084030: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
}

/* Original low-table entry 8c084c14, integer register/stack contract. */
uint32_t uni_extra_aux_noop_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c084c14u, regs);
L_8c084c14:
    // block 0x8c084c14 fp mode pr=? sz=?
    // 0x8c084c14: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c084c16: mov.l r4,@(8,r15)
    uni_extra_write32(memory, 0x8c084c16u, regs->r[15] + 8u, regs->r[4]);
    // 0x8c084c18: mov.l r5,@(4,r15)
    uni_extra_write32(memory, 0x8c084c18u, regs->r[15] + 4u, regs->r[5]);
    // 0x8c084c1a: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c084c1c: add #3,r3
    regs->r[3] += (uint32_t)(3);
    // 0x8c084c1e: mov.b r6,@r3
    uni_extra_write8(memory, 0x8c084c1eu, regs->r[3], (uint8_t)(regs->r[6]));
    // 0x8c084c20: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c084c22: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c084c24: rts
    regs->cycles += 10;
    {

        // 0x8c084c26: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
}

/* Original low-table entry 8c084d02, integer register/stack contract. */
uint32_t uni_extra_aux_pair_scaled4_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c084d02u, regs);
L_8c084d02:
    // block 0x8c084d02 fp mode pr=? sz=?
    // 0x8c084d02: add #-20,r15
    regs->r[15] += (uint32_t)((-20));
    // 0x8c084d04: mov.l r4,@(16,r15)
    uni_extra_write32(memory, 0x8c084d04u, regs->r[15] + 16u, regs->r[4]);
    // 0x8c084d06: mov.l r5,@(12,r15)
    uni_extra_write32(memory, 0x8c084d06u, regs->r[15] + 12u, regs->r[5]);
    // 0x8c084d08: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c084d0a: add #11,r3
    regs->r[3] += (uint32_t)(11);
    // 0x8c084d0c: mov.b r6,@r3
    uni_extra_write8(memory, 0x8c084d0cu, regs->r[3], (uint8_t)(regs->r[6]));
    // 0x8c084d0e: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c084d0eu, regs->r[15] + 16u);
    // 0x8c084d10: add #2,r2
    regs->r[2] += (uint32_t)(2);
    // 0x8c084d12: mov.l r2,@(16,r15)
    uni_extra_write32(memory, 0x8c084d12u, regs->r[15] + 16u, regs->r[2]);
    // 0x8c084d14: add #-2,r2
    regs->r[2] += (uint32_t)((-2));
    // 0x8c084d16: mov.w @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c084d16u, regs->r[2]))));
    // 0x8c084d18: mov.l r3,@r15
    uni_extra_write32(memory, 0x8c084d18u, regs->r[15], regs->r[3]);
    // 0x8c084d1a: mov.l @(16,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c084d1au, regs->r[15] + 16u);
    // 0x8c084d1c: mov.w @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(uni_extra_read16(memory, 0x8c084d1cu, regs->r[2]))));
    // 0x8c084d1e: mov.l r3,@(4,r15)
    uni_extra_write32(memory, 0x8c084d1eu, regs->r[15] + 4u, regs->r[3]);
    // 0x8c084d20: mov.b @(11,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(uni_extra_read8(memory, 0x8c084d20u, regs->r[15] + 11u))));
    // 0x8c084d22: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c084d24: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c084d26: bt 0x8c084d30
    regs->cycles += 19;
    if (regs->t) { regs->cycles += 1; goto L_8c084d30; }
L_8c084d28:
    // block 0x8c084d28 fp mode pr=? sz=?
    // 0x8c084d28: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c084d2a: bt 0x8c084d44
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c084d44; }
L_8c084d2c:
    // block 0x8c084d2c fp mode pr=? sz=?
    // 0x8c084d2c: bra 0x8c084d58
    regs->cycles += 2;
    {
        // 0x8c084d2e: nop (delay slot)
        /* nop */
        goto L_8c084d58;
    }
L_8c084d30:
    // block 0x8c084d30 fp mode pr=? sz=?
    // 0x8c084d30: mov.l @(12,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c084d30u, regs->r[15] + 12u);
    // 0x8c084d32: mov.l @r15,r2
    regs->r[2] = uni_extra_read32(memory, 0x8c084d32u, regs->r[15]);
    // 0x8c084d34: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c084d36: mov.l r2,@(8,r3)
    uni_extra_write32(memory, 0x8c084d36u, regs->r[3] + 8u, regs->r[2]);
    // 0x8c084d38: mov.l @(12,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c084d38u, regs->r[15] + 12u);
    // 0x8c084d3a: mov.l @(4,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c084d3au, regs->r[15] + 4u);
    // 0x8c084d3c: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c084d3e: mov.l r2,@(16,r3)
    uni_extra_write32(memory, 0x8c084d3eu, regs->r[3] + 16u, regs->r[2]);
    // 0x8c084d40: bra 0x8c084d58
    regs->cycles += 10;
    {
        // 0x8c084d42: nop (delay slot)
        /* nop */
        goto L_8c084d58;
    }
L_8c084d44:
    // block 0x8c084d44 fp mode pr=? sz=?
    // 0x8c084d44: mov.l @(12,r15),r1
    regs->r[1] = uni_extra_read32(memory, 0x8c084d44u, regs->r[15] + 12u);
    // 0x8c084d46: mov.l @r15,r3
    regs->r[3] = uni_extra_read32(memory, 0x8c084d46u, regs->r[15]);
    // 0x8c084d48: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c084d4a: mov.l r3,@(12,r1)
    uni_extra_write32(memory, 0x8c084d4au, regs->r[1] + 12u, regs->r[3]);
    // 0x8c084d4c: mov.l @(12,r15),r2
    regs->r[2] = uni_extra_read32(memory, 0x8c084d4cu, regs->r[15] + 12u);
    // 0x8c084d4e: mov.l @(4,r15),r3
    regs->r[3] = uni_extra_read32(memory, 0x8c084d4eu, regs->r[15] + 4u);
    // 0x8c084d50: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c084d52: mov.l r3,@(20,r2)
    uni_extra_write32(memory, 0x8c084d52u, regs->r[2] + 20u, regs->r[3]);
    // 0x8c084d54: bra 0x8c084d58
    regs->cycles += 10;
    {
        // 0x8c084d56: nop (delay slot)
        /* nop */
        goto L_8c084d58;
    }
L_8c084d58:
    // block 0x8c084d58 fp mode pr=? sz=?
    // 0x8c084d58: mov #4,r0
    regs->r[0] = (uint32_t)(4);
    // 0x8c084d5a: add #20,r15
    regs->r[15] += (uint32_t)(20);
    // 0x8c084d5c: rts
    regs->cycles += 4;
    {

        // 0x8c084d5e: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
}

/* 0x8C0BF2B8 | uni_a029_0bf2b8 | semantic RAM domain
 * The first output may modify the second gate or the second source. Preserve
 * input/source read order and reload flags after writing the first word. */
uint32_t uni_a029_0bf2b8(uint32_t actor, uint32_t first, uint32_t second)
{
    uint32_t flags, input, source;
    if (actor == 0u) return 0u;
    flags = hal_mem_read8(actor + 0x8Cu);
    input = hal_mem_read16(first);
    source = hal_mem_read16(actor);
    hal_mem_write16(first, (uint16_t)((flags & 2u) != 0u ? source + input : source - input));
    flags = hal_mem_read8(actor + 0x8Cu);
    input = hal_mem_read16(second);
    source = hal_mem_read16(actor + 2u);
    hal_mem_write16(second, (uint16_t)((flags & 1u) != 0u ? source + input : source - input));
    return 1u;
}

static uint16_t uni_a029_resource_word(uint32_t *cursor)
{
    uint32_t next = *cursor + 2u;
    uint32_t address;
    if ((next & 3u) != 0u) next = *cursor + 4u;
    *cursor = next;
    address = next - 2u;
    if ((address & 3u) != 0u) address = next - 4u;
    return hal_mem_read16(address);
}

/* Private-frame view of BF2B8. These two host words represent locals that
 * cannot alias the actor in this semantic contract; guest-pointer callers
 * use uni_a029_0bf2b8, which retains general RAM aliasing. */
static uint32_t uni_a029_adjust_private_words(uint32_t actor, uint16_t *first, uint16_t *second)
{
    uint32_t flags, source;
    if (actor == 0u) return 0u;
    flags = hal_mem_read8(actor + 0x8Cu);
    source = hal_mem_read16(actor);
    *first = (uint16_t)((flags & 2u) != 0u ? source + *first : source - *first);
    flags = hal_mem_read8(actor + 0x8Cu);
    source = hal_mem_read16(actor + 2u);
    *second = (uint16_t)((flags & 1u) != 0u ? source + *second : source - *second);
    return 1u;
}

/* Common initialization of the two effects in 0C3B34, preserving all external
 * access order. The first/second distinction only selects animation and type. */
static void uni_a029_resource_effect_setup(uint32_t effect, uint32_t parent, uint32_t selector,
    uint32_t which, uint16_t x, uint16_t y, const UniSec4Calls *calls)
{
    uint32_t value, bits, type, descriptor;
    float offset;
    if (selector == 74u) {
        (void)uni_request_animation(67u + which, effect + 0x268u);
    } else {
        hal_mem_write16(effect + 0xEAu, 49u);
        value = uni_8c0bca62(49u);
        (void)uni_sec4_original_call(calls, 0x8C0939B0u, 3u, effect + 0x9Cu, 0x8C12AFECu, value);
        (void)uni_request_animation((selector + 0xFFC6u) * 3u + which, effect + 0x268u);
    }
    hal_mem_write32(effect + 0x5E8u, 0x8C12CAC5u);
    value = hal_mem_read32(parent + 0xDCu) & 63u;
    hal_mem_write32(effect + 0xDCu, value);
    value = hal_mem_read32(effect + 0xDCu);
    hal_mem_write32(effect + 0xDCu, value | 0x10000u);
    value = hal_mem_read8(effect + 0x8Cu);
    hal_mem_write8(effect + 0x8Cu, (uint8_t)(value & 0xFDu));
    bits = hal_mem_read8(parent + 0x8Cu) & 2u;
    value = hal_mem_read8(effect + 0x8Cu);
    hal_mem_write8(effect + 0x8Cu, (uint8_t)(value | bits));
    hal_mem_write16(effect + 0xF2u, 0xFFFFu);
    hal_mem_write16(effect + 0x5E0u, 0u);
    hal_mem_write16(effect, x);
    hal_mem_write16(effect + 2u, y);
    hal_mem_write8(effect + 8u, (uint8_t)(10u - which));
    type = (uint32_t)(int32_t)(int8_t)hal_mem_read8(effect + 8u);
    descriptor = hal_mem_read32(effect + 0xDCu);
    offset = uni_8c08d170(descriptor, type);
    memcpy(&bits, &offset, sizeof bits);
    hal_mem_write32(effect + 4u, bits);
}

/* 0x8C0C3B34 | uni_a029_0c3b34 | lifted, NOT accepted
 * Original frame-local words become disjoint host locals. Allocation and
 * known services are C; unknown external effects remain explicit callbacks.
 * BF808/010978 leaks prior guest-frame bytes into command RAM: this prototype
 * cannot yet replace the original handler. See the dated composition report. */
uint32_t uni_a029_0c3b34(uint32_t selector, uint32_t context, uint32_t arguments,
    const UniSec4Calls *calls)
{
    const uint32_t parent = hal_mem_read32(context + 0x10u);
    uint16_t x = uni_a029_resource_word(&arguments);
    uint16_t y = uni_a029_resource_word(&arguments);
    const uint16_t original_x = x, original_y = y;
    const uint32_t allocation[6] = {context, 0u, 0x8C0C6056u, 0u, 0u, 0u};
    uint32_t first, second, effect;
    selector &= 0xFFu;
    if (uni_a029_adjust_private_words(parent, &x, &y) == 0u) return 0u;
    first = uni_8c0b16d4(allocation, calls);
    if (first == 0u) return 0u;
    effect = hal_mem_read32(first + 0x10u);
    uni_a029_resource_effect_setup(effect, parent, selector, 0u, x, y, calls);
    second = uni_8c0b16d4(allocation, calls);
    if (second == 0u) {
        (void)uni_interp_forward_object(first);
        return 0u;
    }
    effect = hal_mem_read32(second + 0x10u);
    uni_a029_resource_effect_setup(effect, parent, selector, 1u, x, y, calls);
    (void)uni_sec4_original_call(calls, 0x8C0BF808u, 1u, 0u, 0u, 0u);
    if ((hal_mem_read8(parent + 0x59Cu) & 4u) == 0u)
        (void)uni_sec4_original_call(calls, 0x8C0A2060u, 2u, (selector - 23u) | 0x100u, 0u, 0u);
    (void)uni_sec4_original_call(calls, 0x8C0C62D6u, 3u, first,
        (uint32_t)(int32_t)(int16_t)original_x, (uint32_t)(int32_t)(int16_t)original_y);
    (void)uni_sec4_original_call(calls, 0x8C0C62D6u, 3u, second,
        (uint32_t)(int32_t)(int16_t)original_x, (uint32_t)(int32_t)(int16_t)original_y);
    return first;
}

/* 0x8C0C6338 | uni_a029_0c6338 | semantic RAM domain
 * Keep the stack-argument cursor and all three indirect call sites explicit.
 * Callback targets are still original guest functions until recovered. */
uint32_t uni_a029_0c6338(uint32_t selector, uint32_t arguments, const UniSec4Calls *calls)
{
    uint32_t low, high, cursor, context, actor, target, result = 0u;
    selector &= 0xFFFFu;
    low = selector & 0xFFu;
    high = selector & 0xFF00u;
    cursor = arguments + 4u;
    if ((cursor & 3u) != 0u) cursor = arguments + 8u;
    if ((high & 0x1000u) != 0u) {
        const uint32_t first = (uint32_t)(int32_t)(int16_t)uni_a029_resource_word(&cursor);
        const uint32_t second = (uint32_t)(int32_t)(int16_t)uni_a029_resource_word(&cursor);
        selector &= 0xEFFFu;
        context = hal_mem_read32(arguments);
        (void)uni_a029_0c6200(selector, context, first, second);
    } else if ((high & 0x100u) != 0u) {
        target = hal_mem_read32(0x8C12CA70u + low * 4u);
        context = hal_mem_read32(arguments);
        result = uni_sec4_original_call(calls, target, 3u, low, context, cursor);
    } else {
        context = hal_mem_read32(arguments);
        actor = hal_mem_read32(context + 0x10u);
        if (low < 224u) {
            if ((high & 0x800u) != 0u) {
                const uint32_t flags = hal_mem_read8(actor + 0x59Cu);
                hal_mem_write8(actor + 0x59Cu, (uint8_t)(flags | 4u));
            }
            if (low < 96u) {
                target = hal_mem_read32(0x8C12CAE8u + low * 4u);
                context = hal_mem_read32(arguments);
                result = uni_sec4_original_call(calls, target, 3u, low, context, cursor);
            }
            {
                const uint32_t flags = hal_mem_read8(actor + 0x59Cu);
                hal_mem_write8(actor + 0x59Cu, (uint8_t)(flags & 0xFBu));
            }
        } else {
            low -= 224u;
            target = hal_mem_read32(0x8C12EC94u + (uint32_t)hal_mem_read16(actor + 0xEAu) * 4u);
            target = hal_mem_read32(target + low * 4u);
            context = hal_mem_read32(arguments);
            result = uni_sec4_original_call(calls, target, 3u, low, context, cursor);
        }
    }
    if (result != 0u) {
        actor = hal_mem_read32(result + 0x10u);
        hal_mem_write16(actor + 0x60Au, (uint16_t)selector);
    }
    return result;
}

/* 0x8C0824B8 | semantic RAM-domain resource drain.
 * The guest pushes three words before calling 0C6338. Keep those words in an
 * explicit caller-owned guest frame because the dispatcher reads them through
 * RAM (including its alignment-sensitive cursor); host locals or r5-r7 are not
 * an equivalent ABI. Row +0 and signed words at +8/+10 become outgoing
 * SP+0/+4/+8; row +4 supplies the dispatcher selector. The loop bound is
 * re-read each pass. */
uint32_t uni_a029_0824b8(const UniSec4Calls *calls)
{
    if (calls == 0 || calls->resource_dispatch_scratch == 0u || calls->invoke == 0)
        abort();
    uint32_t i = 0u;
    const uint32_t arguments = calls->resource_dispatch_scratch;
    while (i < hal_mem_read8(0x8C217924u)) {
        const uint32_t entry = 0x8C217928u + i * 12u;
        const uint32_t last = (uint32_t)(int32_t)(int16_t)hal_mem_read16(entry + 10u);
        hal_mem_write32(arguments + 8u, last);
        const uint32_t middle = (uint32_t)(int32_t)(int16_t)hal_mem_read16(entry + 8u);
        hal_mem_write32(arguments + 4u, middle);
        const uint32_t first = hal_mem_read32(entry);
        hal_mem_write32(arguments, first);
        const uint32_t selector = hal_mem_read32(entry + 4u);
        (void)uni_a029_0c6338(selector, arguments, calls);
        ++i;
    }
    hal_mem_write8(0x8C217924u, 0u);
    return 0u;
}

/* 0x8C0C6200 | uni_a029_0c6200 | semantic RAM domain
 * Three 12-byte records on the resolved actor; preserve the descriptor read
 * and the second count read even though the side bits only lived on stack. */
uint32_t uni_a029_0c6200(uint32_t selector, uint32_t context, uint32_t first, uint32_t second)
{
    uint32_t actor, count, slot, flags;
    if (context == 0u) return 0u; /* Original leaves incoming r0 unspecified. */
    actor = hal_mem_read32(context + 0x10u);
    if (hal_mem_read8(actor + 0x5A8u) >= 3u) return 0x5A8u;
    (void)hal_mem_read32(actor + 0xDCu);
    count = hal_mem_read8(actor + 0x5A8u);
    flags = hal_mem_read8(actor + 0x59Cu);
    hal_mem_write8(actor + 0x59Cu, (uint8_t)(flags | 1u));
    slot = actor + 0x5ACu + count * 12u;
    hal_mem_write16(slot, (uint16_t)selector);
    hal_mem_write32(slot + 4u, context);
    hal_mem_write16(slot + 8u, (uint16_t)first);
    hal_mem_write16(slot + 10u, (uint16_t)second);
    count = hal_mem_read8(actor + 0x5A8u);
    hal_mem_write8(actor + 0x5A8u, (uint8_t)(count + 1u));
    return 0x5A8u;
}

/* 0x8C0B1804 | uni_a029_0b1804 | semantic RAM domain
 * Queue pairs retain the original counter/descriptor re-reads: a destination
 * may alias the object's descriptor. Resolver result must be ordinary RAM. */
uint32_t uni_a029_0b1804(uint32_t object)
{
    const uint32_t resolved = uni_8c0a3806(hal_mem_read32(object + 0xDCu));
    uint32_t count;
    if ((hal_mem_read8(resolved + 0x4F0u) & 0x80u) != 0u) return 0xFFFFFFFFu;
    if ((hal_mem_read16(object + 0x3A4u) & 0x80u) != 0u) return 0xFFFFFFFFu;
    if (hal_mem_read16(0x8C35A99Cu) >= 64u) return 0xFFFFFFFFu;
    count = hal_mem_read16(0x8C35A99Cu);
    hal_mem_write32(0x8C35A79Cu + count * 8u, object);
    count = hal_mem_read16(0x8C35A99Cu);
    {
        const uint32_t descriptor = hal_mem_read32(object + 0xDCu);
        hal_mem_write32(0x8C35A7A0u + count * 8u, descriptor);
    }
    count = hal_mem_read16(0x8C35A99Cu);
    hal_mem_write16(0x8C35A99Cu, (uint16_t)(count + 1u));
    return 0u;
}

/* Semantic RAM view of 0x8C079230. A029 ignores r0 but the API retains it.
 * No guest frame is synthesized: use the register API for the live CPU ABI.
 * The pointed byte must be ordinary mapped RAM, like the semantic HAL caller. */
uint32_t uni_a029_079230(uint32_t object)
{
    uint32_t value = hal_mem_read8(object + 0x281u);
    if ((value & 8u) == 0u) return value;
    value = hal_mem_read32(object + 0x270u);
    if ((value & 32u) == 0u) return value;
    if (hal_mem_read32(object + 0x200u) != 0u) {
        uint32_t cursor = hal_mem_read32(object + 0x200u);
        hal_mem_write32(object + 0x200u, cursor + 1u);
        cursor = hal_mem_read32(object + 0x200u);
        value = hal_mem_read8(cursor);
        hal_mem_write8(object + 0x204u, (uint8_t)value);
    } else hal_mem_write8(object + 0x204u, 0u);
    value = hal_mem_read32(object + 0x498u) | 128u;
    hal_mem_write32(object + 0x498u, value);
    return value;
}

/* 0x8C079230: preserve the pointer re-reads and the emitted fast-read path.
 * The meaning of object+0x200/+0x204 is not named without consumer evidence. */
uint32_t uni_a029_079230_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                            const UniExtraMemory *memory)
{
    if (!memory || !memory->read_fast || !memory->write) abort();
    if (calls && calls->poll) calls->poll(calls->context, 0x8c079230u, regs);
    regs->r[15] -= 16u;
    uni_extra_write32(memory, 0x8c079232u, regs->r[15] + 12u, regs->r[4]);
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + 12u, 32u);
    regs->r[1] = 641u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)memory->read_fast(memory->context, regs->r[1] + regs->r[0], 8u);
    regs->r[0] &= 255u;
    regs->t = (regs->r[0] & 8u) == 0u;
    regs->cycles += 8u;
    if (regs->t) { regs->cycles += 1u; goto done_079230; }
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + 12u, 32u);
    regs->r[2] = 624u;
    regs->r[0] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    regs->t = (regs->r[0] & 32u) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto done_079230; }
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + 12u, 32u);
    regs->r[0] = 512u;
    regs->r[3] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    regs->t = regs->r[3] == 0u;
    regs->cycles += 5u;
    if (!regs->t) {
        regs->r[3] = memory->read_fast(memory->context, regs->r[15] + 12u, 32u);
        regs->r[0] = 512u;
        regs->r[2] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
        regs->r[2] += 1u;
        uni_extra_write32(memory, 0x8c07925cu, regs->r[3] + regs->r[0], regs->r[2]);
        regs->r[3] = memory->read_fast(memory->context, regs->r[15] + 12u, 32u);
        regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 12u, 32u);
        regs->r[0] = 512u;
        regs->r[1] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
        regs->r[2] = (uint32_t)(int32_t)(int8_t)memory->read_fast(memory->context, regs->r[1], 8u);
        regs->r[0] = 516u;
        uni_extra_write8(memory, 0x8c07926au, regs->r[3] + regs->r[0], (uint8_t)regs->r[2]);
        regs->cycles += 14u;
    } else {
        regs->cycles += 1u;
        regs->r[1] = memory->read_fast(memory->context, regs->r[15] + 12u, 32u);
        regs->r[3] = 0u; regs->r[0] = 516u;
        uni_extra_write8(memory, 0x8c079280u, regs->r[1] + regs->r[0], (uint8_t)regs->r[3]);
        regs->cycles += 4u;
    }
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + 12u, 32u);
    regs->r[0] = 1176u;
    regs->r[0] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    regs->r[0] |= 128u;
    regs->r[1] = 1176u; regs->r[1] += regs->r[3];
    uni_extra_write32(memory, 0x8c07928eu, regs->r[1], regs->r[0]);
    regs->cycles += 7u;
done_079230:
    regs->r[15] += 16u; regs->cycles += 3u; regs->pc = regs->pr;
    return regs->r[0];
}

static uint32_t uni_extra_f32_bits(float value)
{
    uint32_t bits; memcpy(&bits, &value, sizeof bits); return bits;
}
static double uni_extra_get_dr(const UniExtraFpuRegs *fpu, unsigned n)
{
    const uint64_t bits = ((uint64_t)fpu->fr[n] << 32) | fpu->fr[n + 1u];
    double value; memcpy(&value, &bits, sizeof value); return value;
}
static void uni_extra_set_dr(UniExtraFpuRegs *fpu, unsigned n, double value)
{
    uint64_t bits; memcpy(&bits, &value, sizeof bits);
    fpu->fr[n] = (uint32_t)(bits >> 32); fpu->fr[n + 1u] = (uint32_t)bits;
}

/* Original 8c095110. The single-precision path is u8.8 conversion; keep the
 * full emitted PR/SZ branches rather than extending that formula to all modes.
 * Fast reads must retain their observer bypass when the runtime enables it. */
uint32_t uni_extra_u8_8_to_float(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                               const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!memory || !memory->read || !memory->write || !memory->read_fast ||
        !memory->read_plain || !memory->write32_plain) abort();
    if (calls && calls->poll) calls->poll(calls->context, 0x8c095110u, fpu);
    regs->r[15] -= 12u;
    regs->r[3] = regs->r[15] + 10u;
    uni_extra_write16(memory, 0x8c095116u, regs->r[3], (uint16_t)regs->r[4]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)memory->read_fast(memory->context, regs->r[15] + 10u, 16u);
    regs->r[0] &= 65535u; regs->r[0] >>= 8;
    uni_extra_write8(memory, 0x8c09511eu, regs->r[15], (uint8_t)regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)memory->read_fast(memory->context, regs->r[15] + 10u, 8u);
    uni_extra_write8(memory, 0x8c095122u, regs->r[15] + 1u, (uint8_t)regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)memory->read_fast(memory->context, regs->r[15] + 1u, 8u);
    regs->r[3] = regs->r[0] & 255u; fpu->fpul = regs->r[3];
    if (fpu->fpscr & (1u << 19)) uni_extra_set_dr(fpu, 2u, (double)(int32_t)fpu->fpul);
    else fpu->fr[3] = uni_extra_f32_bits((float)(int32_t)fpu->fpul);
    regs->r[0] = 0x8c09514cu;
    if (fpu->fpscr & (1u << 20)) {
        const uint32_t address = regs->r[0];
        const uint32_t high = memory->read_plain(memory->context, address, 32u);
        const uint32_t low = memory->read_plain(memory->context, address + 4u, 32u);
        fpu->fr[2] = high; fpu->fr[3] = low;
    } else fpu->fr[2] = memory->read_fast(memory->context, regs->r[0], 32u);
    if (fpu->fpscr & (1u << 19)) {
        const double value = uni_extra_get_dr(fpu, 2u);
        uni_extra_set_dr(fpu, 2u, value / value);
    } else fpu->fr[3] = uni_extra_f32_bits(uni_script_float_from_bits(fpu->fr[3]) / uni_script_float_from_bits(fpu->fr[2]));
    regs->r[3] = (uint32_t)(int32_t)(int8_t)memory->read_fast(memory->context, regs->r[15], 8u);
    regs->r[3] &= 255u; fpu->fpul = regs->r[3];
    if (fpu->fpscr & (1u << 19)) uni_extra_set_dr(fpu, 0u, (double)(int32_t)fpu->fpul);
    else fpu->fr[1] = uni_extra_f32_bits((float)(int32_t)fpu->fpul);
    if (fpu->fpscr & (1u << 19)) uni_extra_set_dr(fpu, 2u, uni_extra_get_dr(fpu, 2u) + uni_extra_get_dr(fpu, 0u));
    else fpu->fr[3] = uni_extra_f32_bits(uni_script_float_from_bits(fpu->fr[3]) + uni_script_float_from_bits(fpu->fr[1]));
    regs->r[0] = 4u;
    if (fpu->fpscr & (1u << 20)) {
        const uint32_t address = regs->r[15] + regs->r[0], high = fpu->xf[2], low = fpu->xf[3];
        memory->write32_plain(memory->context, address, high);
        memory->write32_plain(memory->context, address + 4u, low);
    } else uni_extra_write32(memory, 0x8c095140u, regs->r[15] + regs->r[0], fpu->fr[3]);
    if (fpu->fpscr & (1u << 20)) { fpu->fr[0] = fpu->xf[2]; fpu->fr[1] = fpu->xf[3]; }
    else fpu->fr[0] = fpu->fr[3];
    regs->r[15] += 12u; regs->cycles += 29u; regs->pc = regs->pr;
    return regs->r[0];
}

/* E: convert the operand through the explicit full-FPU callee bridge, then
 * spill FR0 before reading the mode. Pair accesses are ordinary, not tagged.
 * The emitted reference folds the helper address from the original literal;
 * this body preserves that contract, not mutable-code/literal semantics. */
uint32_t uni_extra_aux_operand_float_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                                        const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read || !memory->write ||
        !memory->read_plain || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8c084c86u, fpu);
    regs->r[15] -= 4u;
    uni_extra_write32(memory, 0x8c084c86u, regs->r[15], regs->pr);
    regs->r[15] -= 16u;
    uni_extra_write32(memory, 0x8c084c8au, regs->r[15] + 12u, regs->r[4]);
    uni_extra_write32(memory, 0x8c084c8cu, regs->r[15] + 8u, regs->r[5]);
    regs->r[3] = regs->r[15] + 7u;
    uni_extra_write8(memory, 0x8c084c92u, regs->r[3], (uint8_t)regs->r[6]);
    regs->r[0] = uni_extra_read32(memory, 0x8c084c94u, regs->r[15] + 12u);
    regs->r[0] += 2u;
    uni_extra_write32(memory, 0x8c084c98u, regs->r[15] + 12u, regs->r[0]);
    regs->r[0] -= 2u;
    regs->r[0] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c084c9cu, regs->r[0]);
    uni_extra_write16(memory, 0x8c084c9eu, regs->r[15] + 4u, (uint16_t)regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c084ca0u, regs->r[15] + 4u);
    regs->r[4] = regs->r[0]; regs->r[3] = 0x8c095110u;
    regs->cycles += 18u; regs->pr = 0x8c084caau; regs->pc = 0x8c084ca6u;
    calls->invoke(calls->context, 0x8c095110u, fpu);
    if (fpu->fpscr & (1u << 20)) {
        const uint32_t address = regs->r[15], high = fpu->fr[0], low = fpu->fr[1];
        memory->write32_plain(memory->context, address, high);
        memory->write32_plain(memory->context, address + 4u, low);
    } else uni_extra_write32(memory, 0x8c084caau, regs->r[15], fpu->fr[0]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)uni_extra_read8(memory, 0x8c084cacu, regs->r[15] + 7u);
    regs->r[0] &= 255u; regs->t = regs->r[0] == 1u; regs->cycles += 5u;
    if (regs->t) {
        regs->cycles += 1u;
        regs->r[3] = uni_extra_read32(memory, 0x8c084cbcu, regs->r[15] + 8u);
        if (fpu->fpscr & (1u << 20)) {
            const uint32_t address = regs->r[15];
            const uint32_t high = memory->read_plain(memory->context, address, 32u);
            const uint32_t low = memory->read_plain(memory->context, address + 4u, 32u);
            fpu->xf[2] = high; fpu->xf[3] = low;
        } else fpu->fr[3] = uni_extra_read32(memory, 0x8c084cbeu, regs->r[15]);
        if (fpu->fpscr & (1u << 20)) {
            const uint32_t address = regs->r[3], high = fpu->xf[2], low = fpu->xf[3];
            memory->write32_plain(memory->context, address, high);
            memory->write32_plain(memory->context, address + 4u, low);
        } else uni_extra_write32(memory, 0x8c084cc0u, regs->r[3], fpu->fr[3]);
        regs->r[3] = uni_extra_read32(memory, 0x8c084cc2u, regs->r[15] + 8u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c084cc6u, regs->r[3] + 8u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c084cc8u, regs->r[15] + 8u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c084cccu, regs->r[3] + 16u, regs->r[2]);
        regs->cycles += 11u;
    } else {
        regs->t = regs->r[0] == 2u; regs->cycles += 2u;
        if (regs->t) {
            regs->cycles += 1u;
            regs->r[1] = uni_extra_read32(memory, 0x8c084cd2u, regs->r[15] + 8u);
            if (fpu->fpscr & (1u << 20)) {
                const uint32_t address = regs->r[15];
                const uint32_t high = memory->read_plain(memory->context, address, 32u);
                const uint32_t low = memory->read_plain(memory->context, address + 4u, 32u);
                fpu->xf[2] = high; fpu->xf[3] = low;
            } else fpu->fr[3] = uni_extra_read32(memory, 0x8c084cd4u, regs->r[15]);
            regs->r[0] = 4u;
            if (fpu->fpscr & (1u << 20)) {
                const uint32_t address = regs->r[1] + regs->r[0], high = fpu->xf[2], low = fpu->xf[3];
                memory->write32_plain(memory->context, address, high);
                memory->write32_plain(memory->context, address + 4u, low);
            } else uni_extra_write32(memory, 0x8c084cd8u, regs->r[1] + regs->r[0], fpu->fr[3]);
            regs->r[3] = uni_extra_read32(memory, 0x8c084cdau, regs->r[15] + 8u);
            regs->r[2] = 0u;
            uni_extra_write32(memory, 0x8c084cdeu, regs->r[3] + 12u, regs->r[2]);
            regs->r[3] = uni_extra_read32(memory, 0x8c084ce0u, regs->r[15] + 8u);
            regs->r[2] = 0u;
            uni_extra_write32(memory, 0x8c084ce4u, regs->r[3] + 20u, regs->r[2]);
            regs->cycles += 12u;
        } else regs->cycles += 2u;
    }
    regs->r[0] = 2u; regs->r[15] += 16u;
    regs->pr = uni_extra_read32(memory, 0x8c084cf4u, regs->r[15]);
    regs->r[15] += 4u; regs->cycles += 5u; regs->pc = regs->pr;
    return regs->r[0];
}

/* D: preserve FR3 and the SZ=1 pair store from XF2/XF3. write_pair in the
 * translated runtime uses two untagged write32 calls, not one write64. */
uint32_t uni_extra_aux_reset_float1_regs(UniExtraFpuRegs *fpu, const UniSec4Calls *calls,
                                      const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (calls && calls->poll) calls->poll(calls->context, 0x8c084c2eu, regs);
    regs->r[15] -= 12u;
    uni_extra_write32(memory, 0x8c084c30u, regs->r[15] + 8u, regs->r[4]);
    uni_extra_write32(memory, 0x8c084c32u, regs->r[15] + 4u, regs->r[5]);
    regs->r[3] = regs->r[15] + 3u;
    uni_extra_write8(memory, 0x8c084c38u, regs->r[3], (uint8_t)regs->r[6]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)uni_extra_read8(memory, 0x8c084c3au, regs->r[15] + 3u);
    regs->r[0] &= 255u;
    regs->t = regs->r[0] == 1u;
    regs->cycles += 10u;
    if (regs->t) {
        regs->cycles += 1u;
        regs->r[3] = uni_extra_read32(memory, 0x8c084c4au, regs->r[15] + 4u);
        fpu->fr[3] = 0x3f800000u;
        if (fpu->fpscr & (1u << 20)) {
            const uint32_t address = regs->r[3], high = fpu->xf[2], low = fpu->xf[3];
            if (memory) {
                if (!memory->write32_plain) abort();
                memory->write32_plain(memory->context, address, high);
                memory->write32_plain(memory->context, address + 4u, low);
            } else { hal_mem_write32(address, high); hal_mem_write32(address + 4u, low); }
        } else uni_extra_write32(memory, 0x8c084c4eu, regs->r[3], fpu->fr[3]);
        regs->r[3] = uni_extra_read32(memory, 0x8c084c50u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c084c54u, regs->r[3] + 8u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c084c56u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c084c5au, regs->r[3] + 16u, regs->r[2]);
        regs->cycles += 11u;
    } else {
        regs->t = regs->r[0] == 2u;
        regs->cycles += 2u;
        if (regs->t) {
            regs->cycles += 1u;
            regs->r[1] = uni_extra_read32(memory, 0x8c084c60u, regs->r[15] + 4u);
            fpu->fr[3] = 0x3f800000u; regs->r[0] = 4u;
            if (fpu->fpscr & (1u << 20)) {
                const uint32_t address = regs->r[1] + regs->r[0], high = fpu->xf[2], low = fpu->xf[3];
                if (memory) {
                    if (!memory->write32_plain) abort();
                    memory->write32_plain(memory->context, address, high);
                    memory->write32_plain(memory->context, address + 4u, low);
                } else { hal_mem_write32(address, high); hal_mem_write32(address + 4u, low); }
            } else uni_extra_write32(memory, 0x8c084c66u, regs->r[1] + regs->r[0], fpu->fr[3]);
            regs->r[3] = uni_extra_read32(memory, 0x8c084c68u, regs->r[15] + 4u);
            regs->r[2] = 0u;
            uni_extra_write32(memory, 0x8c084c6cu, regs->r[3] + 12u, regs->r[2]);
            regs->r[3] = uni_extra_read32(memory, 0x8c084c6eu, regs->r[15] + 4u);
            regs->r[2] = 0u;
            uni_extra_write32(memory, 0x8c084c72u, regs->r[3] + 20u, regs->r[2]);
            regs->cycles += 12u;
        } else regs->cycles += 2u;
    }
    regs->r[0] = 0u; regs->r[15] += 12u; regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

/* Nibble 2: preserve the signed operand's 16-bit stack store and reloads. */
uint32_t uni_extra_raw_channel16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c0839e8u, regs);
    regs->r[15] -= 12u;
    uni_extra_write32(memory, 0x8c0839eau, regs->r[15] + 8u, regs->r[4]);
    uni_extra_write32(memory, 0x8c0839ecu, regs->r[15] + 4u, regs->r[5]);
    regs->r[3] = regs->r[15] + 3u;
    uni_extra_write8(memory, 0x8c0839f2u, regs->r[3], (uint8_t)regs->r[6]);
    regs->r[2] = uni_extra_read32(memory, 0x8c0839f4u, regs->r[15] + 8u);
    regs->r[3] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c0839f6u, regs->r[2]);
    uni_extra_write16(memory, 0x8c0839f8u, regs->r[15], (uint16_t)regs->r[3]);
    regs->r[0] = uni_extra_read8(memory, 0x8c0839fau, regs->r[15] + 3u);
    regs->t = regs->r[0] == 1u;
    regs->cycles += 13u;
    if (regs->t) {
        regs->cycles += 1u;
        regs->r[3] = uni_extra_read32(memory, 0x8c083a0au, regs->r[15] + 4u);
        regs->r[2] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c083a0cu, regs->r[15]);
        uni_extra_write32(memory, 0x8c083a0eu, regs->r[3] + 40u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083a10u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c083a14u, regs->r[3] + 24u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083a16u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c083a1au, regs->r[3] + 32u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083a1cu, regs->r[15] + 4u);
        regs->r[2] = 0u; regs->r[0] = 64u;
        uni_extra_write32(memory, 0x8c083a22u, regs->r[3] + regs->r[0], regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083a24u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c083a28u, regs->r[3] + 52u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083a2au, regs->r[15] + 4u);
        regs->r[2] = 1u; regs->r[0] = 48u;
        uni_extra_write8(memory, 0x8c083a30u, regs->r[3] + regs->r[0], (uint8_t)regs->r[2]);
        regs->cycles += 22u;
    } else {
        regs->t = regs->r[0] == 2u;
        regs->cycles += 2u;
        if (regs->t) {
            regs->cycles += 1u;
            regs->r[1] = uni_extra_read32(memory, 0x8c083a36u, regs->r[15] + 4u);
            regs->r[3] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c083a38u, regs->r[15]);
            uni_extra_write32(memory, 0x8c083a3au, regs->r[1] + 44u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083a3cu, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083a40u, regs->r[2] + 28u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083a42u, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083a46u, regs->r[2] + 36u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083a48u, regs->r[15] + 4u);
            regs->r[3] = 0u; regs->r[0] = 68u;
            uni_extra_write32(memory, 0x8c083a4eu, regs->r[2] + regs->r[0], regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083a50u, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083a54u, regs->r[2] + 56u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083a56u, regs->r[15] + 4u);
            regs->r[3] = 1u; regs->r[0] = 49u;
            uni_extra_write8(memory, 0x8c083a5cu, regs->r[2] + regs->r[0], (uint8_t)regs->r[3]);
            regs->cycles += 22u;
        } else regs->cycles += 2u;
    }
    regs->r[0] = 2u;
    regs->r[15] += 12u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

/* Nibble 7: cursor advances in the saved slot; payload goes to +0x40/+0x44. */
uint32_t uni_extra_flag4_channel16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8c083cf2u, regs);
    regs->r[15] -= 12u;
    uni_extra_write32(memory, 0x8c083cf4u, regs->r[15] + 8u, regs->r[4]);
    uni_extra_write32(memory, 0x8c083cf6u, regs->r[15] + 4u, regs->r[5]);
    regs->r[3] = regs->r[15] + 3u;
    uni_extra_write8(memory, 0x8c083cfcu, regs->r[3], (uint8_t)regs->r[6]);
    regs->r[2] = uni_extra_read32(memory, 0x8c083cfeu, regs->r[15] + 8u);
    regs->r[2] += 2u;
    uni_extra_write32(memory, 0x8c083d02u, regs->r[15] + 8u, regs->r[2]);
    regs->r[2] -= 2u;
    regs->r[3] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c083d06u, regs->r[2]);
    uni_extra_write16(memory, 0x8c083d08u, regs->r[15], (uint16_t)regs->r[3]);
    regs->r[0] = uni_extra_read8(memory, 0x8c083d0au, regs->r[15] + 3u);
    regs->t = regs->r[0] == 1u;
    regs->cycles += 16u;
    if (regs->t) {
        regs->cycles += 1u;
        regs->r[3] = uni_extra_read32(memory, 0x8c083d1au, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c083d1eu, regs->r[3] + 40u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083d20u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c083d24u, regs->r[3] + 24u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083d26u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c083d2au, regs->r[3] + 32u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083d2cu, regs->r[15] + 4u);
        regs->r[2] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c083d2eu, regs->r[15]); regs->r[0] = 64u;
        uni_extra_write32(memory, 0x8c083d32u, regs->r[3] + regs->r[0], regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083d34u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8c083d38u, regs->r[3] + 52u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8c083d3au, regs->r[15] + 4u);
        regs->r[2] = 4u; regs->r[0] = 48u;
        uni_extra_write8(memory, 0x8c083d40u, regs->r[3] + regs->r[0], (uint8_t)regs->r[2]);
        regs->cycles += 22u;
    } else {
        regs->t = regs->r[0] == 2u;
        regs->cycles += 2u;
        if (regs->t) {
            regs->cycles += 1u;
            regs->r[1] = uni_extra_read32(memory, 0x8c083d46u, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083d4au, regs->r[1] + 44u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083d4cu, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083d50u, regs->r[2] + 28u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083d52u, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083d56u, regs->r[2] + 36u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083d58u, regs->r[15] + 4u);
            regs->r[3] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c083d5au, regs->r[15]); regs->r[0] = 68u;
            uni_extra_write32(memory, 0x8c083d5eu, regs->r[2] + regs->r[0], regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083d60u, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083d64u, regs->r[2] + 56u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083d66u, regs->r[15] + 4u);
            regs->r[3] = 4u; regs->r[0] = 49u;
            uni_extra_write8(memory, 0x8c083d6cu, regs->r[2] + regs->r[0], (uint8_t)regs->r[3]);
            regs->cycles += 22u;
        } else regs->cycles += 2u;
    }
    regs->r[0] = 2u;
    regs->r[15] += 12u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

/* Nibble 1 saves stream without dereferencing it; reload destination after stores. */
uint32_t uni_extra_reset_channel_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                    const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8C083966u, regs);
    regs->r[15] -= 12u;
    uni_extra_write32(memory, 0x8C083968u, regs->r[15] + 8u, regs->r[4]);
    uni_extra_write32(memory, 0x8C08396Au, regs->r[15] + 4u, regs->r[5]);
    regs->r[3] = regs->r[15] + 3u;
    uni_extra_write8(memory, 0x8C083970u, regs->r[3], (uint8_t)regs->r[6]);
    regs->r[0] = uni_extra_read8(memory, 0x8C083972u, regs->r[15] + 3u);
    regs->t = regs->r[0] == 1u;
    regs->cycles += 10u;
    if (regs->t) {
        regs->cycles += 1u;
        regs->r[3] = uni_extra_read32(memory, 0x8C083982u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8C083986u, regs->r[3] + 40u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8C083988u, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8C08398Cu, regs->r[3] + 24u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8C08398Eu, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8C083992u, regs->r[3] + 32u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8C083994u, regs->r[15] + 4u);
        regs->r[2] = 0u; regs->r[0] = 64u;
        uni_extra_write32(memory, 0x8C08399Au, regs->r[3] + regs->r[0], regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8C08399Cu, regs->r[15] + 4u);
        regs->r[2] = 0u;
        uni_extra_write32(memory, 0x8C0839A0u, regs->r[3] + 52u, regs->r[2]);
        regs->r[3] = uni_extra_read32(memory, 0x8C0839A2u, regs->r[15] + 4u);
        regs->r[2] = 1u; regs->r[0] = 48u;
        uni_extra_write8(memory, 0x8C0839A8u, regs->r[3] + regs->r[0], (uint8_t)regs->r[2]);
        regs->cycles += 22u;
    } else {
        regs->t = regs->r[0] == 2u;
        regs->cycles += 2u;
        if (regs->t) {
            regs->cycles += 1u;
            regs->r[1] = uni_extra_read32(memory, 0x8C0839AEu, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8C0839B2u, regs->r[1] + 44u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8C0839B4u, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8C0839B8u, regs->r[2] + 28u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8C0839BAu, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8C0839BEu, regs->r[2] + 36u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8C0839C0u, regs->r[15] + 4u);
            regs->r[3] = 0u; regs->r[0] = 68u;
            uni_extra_write32(memory, 0x8C0839C6u, regs->r[2] + regs->r[0], regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8C0839C8u, regs->r[15] + 4u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8C0839CCu, regs->r[2] + 56u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8C0839CEu, regs->r[15] + 4u);
            regs->r[3] = 1u; regs->r[0] = 49u;
            uni_extra_write8(memory, 0x8C0839D4u, regs->r[2] + regs->r[0], (uint8_t)regs->r[3]);
            regs->cycles += 22u;
        } else regs->cycles += 2u;
    }
    regs->r[0] = 0u;
    regs->r[15] += 12u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

/* Register/stack variant of nibble 4; first signed word x256, second x16. */
uint32_t uni_extra_scaled_pair16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                       const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8C083AFCu, regs);
    regs->r[15] -= 20u;
    uni_extra_write32(memory, 0x8c083afeu, regs->r[15] + 16u, regs->r[4]);
    uni_extra_write32(memory, 0x8c083b00u, regs->r[15] + 12u, regs->r[5]);
    regs->r[3] = regs->r[15] + 11u;
    uni_extra_write8(memory, 0x8c083b06u, regs->r[3], (uint8_t)regs->r[6]);
    regs->r[2] = uni_extra_read32(memory, 0x8c083b08u, regs->r[15] + 16u);
    regs->r[2] += 2u;
    uni_extra_write32(memory, 0x8c083b0cu, regs->r[15] + 16u, regs->r[2]);
    regs->r[2] -= 2u;
    regs->r[3] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c083b10u, regs->r[2]);
    uni_extra_write32(memory, 0x8c083b12u, regs->r[15] + 4u, regs->r[3]);
    regs->r[2] = uni_extra_read32(memory, 0x8c083b14u, regs->r[15] + 16u);
    regs->r[1] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c083b16u, regs->r[2]);
    uni_extra_write32(memory, 0x8c083b18u, regs->r[15], regs->r[1]);
    regs->r[0] = uni_extra_read8(memory, 0x8c083b1au, regs->r[15] + 11u);
    regs->t = regs->r[0] == 1u;
    regs->cycles += 19u;
    if (regs->t) {
        regs->cycles += 1u;
        regs->r[2] = uni_extra_read32(memory, 0x8c083b2au, regs->r[15] + 12u);
        regs->r[3] = 0u;
        uni_extra_write32(memory, 0x8c083b2eu, regs->r[2] + 40u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083b30u, regs->r[15] + 12u);
        regs->r[3] = uni_extra_read32(memory, 0x8c083b32u, regs->r[15] + 4u) << 8;
        uni_extra_write32(memory, 0x8c083b36u, regs->r[2] + 24u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083b38u, regs->r[15] + 12u);
        regs->r[3] = uni_extra_read32(memory, 0x8c083b3au, regs->r[15]) << 4;
        uni_extra_write32(memory, 0x8c083b40u, regs->r[2] + 32u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083b42u, regs->r[15] + 12u);
        regs->r[3] = 0u; regs->r[0] = 64u;
        uni_extra_write32(memory, 0x8c083b48u, regs->r[2] + regs->r[0], regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083b4au, regs->r[15] + 12u);
        regs->r[3] = 0u;
        uni_extra_write32(memory, 0x8c083b4eu, regs->r[2] + 52u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083b50u, regs->r[15] + 12u);
        regs->r[3] = 1u; regs->r[0] = 48u;
        uni_extra_write8(memory, 0x8c083b56u, regs->r[2] + regs->r[0], (uint8_t)regs->r[3]);
        regs->cycles += 25u;
    } else {
        regs->t = regs->r[0] == 2u;
        regs->cycles += 2u;
        if (regs->t) {
            regs->cycles += 1u;
            regs->r[1] = uni_extra_read32(memory, 0x8c083b5cu, regs->r[15] + 12u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083b60u, regs->r[1] + 44u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083b62u, regs->r[15] + 12u);
            regs->r[3] = uni_extra_read32(memory, 0x8c083b64u, regs->r[15] + 4u) << 8;
            uni_extra_write32(memory, 0x8c083b68u, regs->r[2] + 28u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083b6au, regs->r[15] + 12u);
            regs->r[3] = uni_extra_read32(memory, 0x8c083b6cu, regs->r[15]) << 4;
            uni_extra_write32(memory, 0x8c083b72u, regs->r[2] + 36u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083b74u, regs->r[15] + 12u);
            regs->r[3] = 0u; regs->r[0] = 68u;
            uni_extra_write32(memory, 0x8c083b7au, regs->r[2] + regs->r[0], regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083b7cu, regs->r[15] + 12u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083b80u, regs->r[2] + 56u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083b82u, regs->r[15] + 12u);
            regs->r[3] = 1u; regs->r[0] = 49u;
            uni_extra_write8(memory, 0x8c083b88u, regs->r[2] + regs->r[0], (uint8_t)regs->r[3]);
            regs->cycles += 25u;
        } else {
            regs->cycles += 2u;
        }
    }
    regs->r[0] = 4u;
    regs->r[15] += 20u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

/* Register/stack variant of nibble 3; signed operand x256. */
uint32_t uni_extra_scaled_channel256_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                       const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8C083A70u, regs);
    regs->r[15] -= 16u;
    uni_extra_write32(memory, 0x8c083a72u, regs->r[15] + 12u, regs->r[4]);
    uni_extra_write32(memory, 0x8c083a74u, regs->r[15] + 8u, regs->r[5]);
    regs->r[3] = regs->r[15] + 7u;
    uni_extra_write8(memory, 0x8c083a7au, regs->r[3], (uint8_t)regs->r[6]);
    regs->r[2] = uni_extra_read32(memory, 0x8c083a7cu, regs->r[15] + 12u);
    regs->r[3] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c083a7eu, regs->r[2]);
    uni_extra_write32(memory, 0x8c083a80u, regs->r[15], regs->r[3]);
    regs->r[0] = uni_extra_read8(memory, 0x8c083a82u, regs->r[15] + 7u);
    regs->t = regs->r[0] == 1u;
    regs->cycles += 13u;
    if (regs->t) {
        regs->cycles += 1u;
        regs->r[2] = uni_extra_read32(memory, 0x8c083a92u, regs->r[15] + 8u);
        regs->r[3] = 0u;
        uni_extra_write32(memory, 0x8c083a96u, regs->r[2] + 40u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083a98u, regs->r[15] + 8u);
        regs->r[3] = uni_extra_read32(memory, 0x8c083a9au, regs->r[15]) << 8;
        uni_extra_write32(memory, 0x8c083a9eu, regs->r[2] + 24u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083aa0u, regs->r[15] + 8u);
        regs->r[3] = 0u;
        uni_extra_write32(memory, 0x8c083aa4u, regs->r[2] + 32u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083aa6u, regs->r[15] + 8u);
        regs->r[3] = 0u; regs->r[0] = 64u;
        uni_extra_write32(memory, 0x8c083aacu, regs->r[2] + regs->r[0], regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083aaeu, regs->r[15] + 8u);
        regs->r[3] = 0u;
        uni_extra_write32(memory, 0x8c083ab2u, regs->r[2] + 52u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083ab4u, regs->r[15] + 8u);
        regs->r[3] = 1u; regs->r[0] = 48u;
        uni_extra_write8(memory, 0x8c083abau, regs->r[2] + regs->r[0], (uint8_t)regs->r[3]);
        regs->cycles += 23u;
    } else {
        regs->t = regs->r[0] == 2u;
        regs->cycles += 2u;
        if (regs->t) {
            regs->cycles += 1u;
            regs->r[1] = uni_extra_read32(memory, 0x8c083ac0u, regs->r[15] + 8u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083ac4u, regs->r[1] + 44u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083ac6u, regs->r[15] + 8u);
            regs->r[3] = uni_extra_read32(memory, 0x8c083ac8u, regs->r[15]) << 8;
            uni_extra_write32(memory, 0x8c083accu, regs->r[2] + 28u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083aceu, regs->r[15] + 8u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083ad2u, regs->r[2] + 36u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083ad4u, regs->r[15] + 8u);
            regs->r[3] = 0u; regs->r[0] = 68u;
            uni_extra_write32(memory, 0x8c083adau, regs->r[2] + regs->r[0], regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083adcu, regs->r[15] + 8u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083ae0u, regs->r[2] + 56u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083ae2u, regs->r[15] + 8u);
            regs->r[3] = 1u; regs->r[0] = 49u;
            uni_extra_write8(memory, 0x8c083ae8u, regs->r[2] + regs->r[0], (uint8_t)regs->r[3]);
            regs->cycles += 23u;
        } else {
            regs->cycles += 2u;
        }
    }
    regs->r[0] = 2u;
    regs->r[15] += 16u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

uint32_t uni_extra_scaled_channel16_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                                       const UniExtraMemory *memory)
{
    if (calls && calls->poll) calls->poll(calls->context, 0x8C083B9Cu, regs);
    regs->r[15] -= 16u;
    uni_extra_write32(memory, 0x8c083b9eu, regs->r[15] + 12u, regs->r[4]);
    uni_extra_write32(memory, 0x8c083ba0u, regs->r[15] + 8u, regs->r[5]);
    regs->r[3] = regs->r[15] + 7u;
    uni_extra_write8(memory, 0x8c083ba6u, regs->r[3], (uint8_t)regs->r[6]);
    regs->r[2] = uni_extra_read32(memory, 0x8c083ba8u, regs->r[15] + 12u);
    regs->r[3] = (uint32_t)(int32_t)(int16_t)uni_extra_read16(memory, 0x8c083baau, regs->r[2]);
    uni_extra_write32(memory, 0x8c083bacu, regs->r[15], regs->r[3]);
    regs->r[0] = uni_extra_read8(memory, 0x8c083baeu, regs->r[15] + 7u);
    regs->t = regs->r[0] == 1u;
    regs->cycles += 13u;
    if (regs->t) {
        regs->cycles += 1u;
        regs->r[2] = uni_extra_read32(memory, 0x8c083bbeu, regs->r[15] + 8u);
        regs->r[3] = 0u;
        uni_extra_write32(memory, 0x8c083bc2u, regs->r[2] + 40u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083bc4u, regs->r[15] + 8u);
        regs->r[3] = uni_extra_read32(memory, 0x8c083bc6u, regs->r[15]) << 4;
        uni_extra_write32(memory, 0x8c083bccu, regs->r[2] + 32u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083bceu, regs->r[15] + 8u);
        regs->r[3] = 0u; regs->r[0] = 64u;
        uni_extra_write32(memory, 0x8c083bd4u, regs->r[2] + regs->r[0], regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083bd6u, regs->r[15] + 8u);
        regs->r[3] = 0u;
        uni_extra_write32(memory, 0x8c083bdau, regs->r[2] + 52u, regs->r[3]);
        regs->r[2] = uni_extra_read32(memory, 0x8c083bdcu, regs->r[15] + 8u);
        regs->r[3] = 1u; regs->r[0] = 48u;
        uni_extra_write8(memory, 0x8c083be2u, regs->r[2] + regs->r[0], (uint8_t)regs->r[3]);
        regs->cycles += 21u;
    } else {
        regs->t = regs->r[0] == 2u;
        regs->cycles += 2u;
        if (regs->t) {
            regs->cycles += 1u;
            regs->r[1] = uni_extra_read32(memory, 0x8c083be8u, regs->r[15] + 8u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083becu, regs->r[1] + 44u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083beeu, regs->r[15] + 8u);
            regs->r[3] = uni_extra_read32(memory, 0x8c083bf0u, regs->r[15]) << 4;
            uni_extra_write32(memory, 0x8c083bf6u, regs->r[2] + 36u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083bf8u, regs->r[15] + 8u);
            regs->r[3] = 0u; regs->r[0] = 64u;
            uni_extra_write32(memory, 0x8c083bfeu, regs->r[2] + regs->r[0], regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083c00u, regs->r[15] + 8u);
            regs->r[3] = 0u;
            uni_extra_write32(memory, 0x8c083c04u, regs->r[2] + 56u, regs->r[3]);
            regs->r[2] = uni_extra_read32(memory, 0x8c083c06u, regs->r[15] + 8u);
            regs->r[3] = 1u; regs->r[0] = 49u;
            uni_extra_write8(memory, 0x8c083c0cu, regs->r[2] + regs->r[0], (uint8_t)regs->r[3]);
            regs->cycles += 21u;
        } else {
            regs->cycles += 2u;
        }
    }
    regs->r[0] = 2u;
    regs->r[15] += 16u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

/* 0x8C084E96 | uni_descriptor_reset | lifted */
uint32_t uni_descriptor_reset(uint32_t stream, uint32_t destination, uint32_t mode)
{
    return uni_sec10_record_type0_w0(stream, destination, mode);
}
/* 0x8C082408 | uni_queue_extended_position | lifted */
uint32_t uni_queue_extended_position(uint32_t context, uint32_t value, uint32_t x, uint32_t y)
{
    uint32_t index = hal_mem_read8(0x8C217924u);
    hal_mem_write32(0x8C217928u + index*12u, context);
    hal_mem_write32(0x8C21792Cu + index*12u, value);
    hal_mem_write16(0x8C217930u + index*12u, (uint16_t)x);
    hal_mem_write16(0x8C217932u + index*12u, (uint16_t)y);
    index = hal_mem_read8(0x8C217924u);
    hal_mem_write8(0x8C217924u, (uint8_t)(index+1u));
    return 0;
}
/* 0x8C082528 | uni_queue_extended_value | lifted */
uint32_t uni_queue_extended_value(uint32_t context, uint32_t value)
{
    uint32_t index = hal_mem_read8(0x8C217958u);
    hal_mem_write32(0x8C21795Cu + index*8u, context);
    hal_mem_write32(0x8C217960u + index*8u, value);
    index = hal_mem_read8(0x8C217958u);
    hal_mem_write8(0x8C217958u, (uint8_t)(index+1u));
    return 0;
}
/* 0x8C0C5FE0 | uni_reset_collision_work | lifted */
uint32_t uni_reset_collision_work(uint32_t object)
{
    hal_mem_write8(object + 0x59Cu, (uint8_t)(hal_mem_read8(object + 0x59Cu) & 0x18u));
    hal_mem_write8(object + 0x5A8u, 0);
    for (uint32_t i=0;i<4;++i) hal_mem_write16(object + 0x5ACu + i*12u, 0xFFu);
    hal_mem_write32(object + 0x5A0u, 0xFFFFFFFFu);
    hal_mem_write8(object + 0x59Cu, (uint8_t)(hal_mem_read8(object + 0x59Cu) & 0xFDu));
    hal_mem_write32(object + 0x5A4u, 0);
    return 0x5A4u;
}
/* 0x8C0C5FCC | uni_prepare_collision_work | lifted */
uint32_t uni_prepare_collision_work(uint32_t object)
{
    return uni_reset_collision_work(object);
}
/* 0x8C0BD30E | uni_resolve_body_record | lifted */
uint32_t uni_resolve_body_record(uint32_t selector, uint32_t mode, uint32_t style)
{
    uint32_t record;
    mode &= 0xFFu;
    if (mode == 0u) record = uni_resolve_external_parameter(uni_sx16(selector),3u);
    else if (mode == 1u) record = uni_resolve_external_parameter(uni_sx16(selector),4u);
    else return 0;
    return record ? record + (style & 0xFFu)*6u : 0u;
}

/* Bridge dispatcher for the recovered callees. An unknown target is explicit;
 * the caller must resolve it or report an unsupported route, never return a stub.
 */
int uni_animation_invoke_known(uint32_t target, uint32_t a, uint32_t b,
    uint32_t c, uint32_t d, uint32_t *result)
{
    switch (target) {
    case 0x8C08394Cu: *result=uni_extra_noop(a,b,c); break;
    case 0x8C083966u: *result=uni_extra_reset_channel(a,b,c); break;
    case 0x8C084E7Cu: *result=uni_descriptor_noop(a,b,c); break;
    case 0x8C084E96u: *result=uni_descriptor_reset(a,b,c); break;
    case 0x8C084EF0u: *result=uni_sec10_record_type1_w0(a,b,c); break;
    case 0x8C085000u: *result=uni_sec10_record_type1_w2(a,b,c); break;
    case 0x8C085160u: *result=uni_sec10_record_type1_w4(a,b,c); break;
    case 0x8C0852A2u: *result=uni_sec10_record_type1_w6(a,b,c); break;
    case 0x8C084F4Au: *result=uni_sec10_record_type2_w0(a,b,c); break;
    case 0x8C08506Cu: *result=uni_sec10_record_type2_w2(a,b,c); break;
    case 0x8C085234u: *result=uni_sec10_record_type2_w4(a,b,c); break;
    case 0x8C0853D6u: *result=uni_sec10_record_type2_w6(a,b,c); break;
    case 0x8C084FA4u: *result=uni_sec10_record_type3_w0(a,b,c); break;
    case 0x8C0850D0u: *result=uni_sec10_record_type3_w4(a,b,c); break;
    case 0x8C08544Cu: *result=uni_sec10_record_type3_w6(a,b,c); break;
    case 0x8C082408u: *result=uni_queue_extended_position(a,b,c,d); break;
    case 0x8C082528u: *result=uni_queue_extended_value(a,b); break;
    case 0x8C0C5FCCu: *result=uni_prepare_collision_work(a); break;
    case 0x8C0BD30Eu: *result=uni_resolve_body_record(a,b,c); break;
    default: return 0;
    }
    return 1;
}

/* 0x8C0BCFEE | uni_read_external_combat_parameter | verified (13064 cases)
 * Getter zero selects an external array of 18-byte records. Fields 0..13
 * swap adjacent bytes; 10..13 are signed, and 14/15 are signed words.
 * Preserve the table lookup even for an invalid field number.
 */
uint32_t uni_read_external_combat_parameter(uint32_t selector, uint32_t record,
    uint32_t field)
{
    uint32_t base=uni_resolve_external_parameter(selector,0);
    field &= 0xFFu;
    if (!base || field>=16u) return 0;
    base += (record & 0xFFFFu)*18u;
    if (field<14u) {
        uint32_t value=hal_mem_read8(base+(field^1u));
        return field<10u ? value : uni_sx8(value);
    }
    return uni_sx16(hal_mem_read16(base+(field==14u ? 14u : 16u)));
}

/* 0x8C06E3A8: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c06e3a8(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c06e3a8:
    // block 0x8c06e3a8 fp mode pr=? sz=?
    // 0x8c06e3a8: mov.l r8,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->r[8]);
    // 0x8c06e3aa: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c06e3ac: add #-60,r15
    regs->r[15] += (uint32_t)((-60));
    // 0x8c06e3ae: mov.l r4,@(56,r15)
    hal_mem_write32(regs->r[15] + 56u, regs->r[4]);
    // 0x8c06e3b0: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c06e3b2: mov.l r2,@(52,r15)
    hal_mem_write32(regs->r[15] + 52u, regs->r[2]);
    // 0x8c06e3b4: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c06e3b6: mov.l r3,@(48,r15)
    hal_mem_write32(regs->r[15] + 48u, regs->r[3]);
    // 0x8c06e3b8: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c06e3ba: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c06e3bc: mov.w r2,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c06e3be: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c06e3c0: mov #41,r0
    regs->r[0] = (uint32_t)(41);
    // 0x8c06e3c2: mov.b r3,@(r0,r15)
    hal_mem_write8(regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]));
    // 0x8c06e3c4: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c06e3c6: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c06e3c8: mov.b r2,@(r0,r15)
    hal_mem_write8(regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]));
    // 0x8c06e3ca: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c06e3cc: mov.l r3,@(36,r15)
    hal_mem_write32(regs->r[15] + 36u, regs->r[3]);
    // 0x8c06e3ce: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c06e3d0: mov.l r2,@(32,r15)
    hal_mem_write32(regs->r[15] + 32u, regs->r[2]);
    // 0x8c06e3d2: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c06e3d4: mov.l r3,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[3]);
    // 0x8c06e3d6: mov.l @(56,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c06e3d8: mov.w 0x8c06e41a,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c06e3da: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c06e3dc: mov.l 0x8c06e424,r3
    regs->r[3] = 0x8c0a377au;
    // 0x8c06e3de: jsr @r3
    regs->cycles += 29;
    {
        regs->pr = 0x8c06e3e2u;
        // 0x8c06e3e0: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a377au, regs);
        }
    }
L_8c06e3e2:;
    // 0x8c06e3e2: mov.l r0,@(52,r15)
    hal_mem_write32(regs->r[15] + 52u, regs->r[0]);
    // 0x8c06e3e4: mov.l @(16,r0),r3
    regs->r[3] = hal_mem_read32(regs->r[0] + 16u);
    // 0x8c06e3e6: mov.l r3,@(48,r15)
    hal_mem_write32(regs->r[15] + 48u, regs->r[3]);
    // 0x8c06e3e8: mov.l @(56,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c06e3ea: mov.w 0x8c06e41c,r3
    regs->r[3] = (uint32_t)(788);
    // 0x8c06e3ec: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c06e3ee: mov.l r3,@(44,r15)
    hal_mem_write32(regs->r[15] + 44u, regs->r[3]);
    // 0x8c06e3f0: mov.l @(56,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c06e3f2: mov.w 0x8c06e41a,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c06e3f4: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c06e3f6: mov.l 0x8c06e428,r3
    regs->r[3] = 0x8c0a3836u;
    // 0x8c06e3f8: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c06e3fcu;
        // 0x8c06e3fa: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3836u, regs);
        }
    }
L_8c06e3fc:;
    // 0x8c06e3fc: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c06e3fe: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e400: mov.w 0x8c06e41e,r0
    regs->r[0] = (uint32_t)(240);
    // 0x8c06e402: mov.w @(r0,r3),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + regs->r[0]))));
    // 0x8c06e404: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c06e406: mov.w r2,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c06e408: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c06e40a: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c06e40c: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c06e40e: mov.w 0x8c06e420,r2
    regs->r[2] = (uint32_t)(288);
    // 0x8c06e410: cmp/ge r2,r3
    regs->t = (int32_t)(regs->r[3]) >= (int32_t)(regs->r[2]);
    // 0x8c06e412: bf 0x8c06e440
    regs->cycles += 12;
    if (!regs->t) { regs->cycles += 1; goto L_8c06e440; }
L_8c06e414:
    // block 0x8c06e414 fp mode pr=? sz=?
    // 0x8c06e414: mov.l @(56,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c06e416: bra 0x8c06e42c
    regs->cycles += 3;
    {
        // 0x8c06e418: nop (delay slot)
        goto L_8c06e42c;
    }
L_8c06e42c:
    // block 0x8c06e42c fp mode pr=? sz=?
    // 0x8c06e42c: mov.w 0x8c06e4be,r0
    regs->r[0] = (uint32_t)(1292);
    // 0x8c06e42e: mov.w @(r0,r1),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1] + regs->r[0]))));
    // 0x8c06e430: mov.l 0x8c06e4c8,r1
    regs->r[1] = 0x0000ffffu;
    // 0x8c06e432: cmp/eq r1,r3
    regs->t = regs->r[3] == regs->r[1];
    // 0x8c06e434: bf 0x8c06e440
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c06e440; }
L_8c06e436:
    // block 0x8c06e436 fp mode pr=? sz=?
    // 0x8c06e436: mov.l @(56,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c06e438: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c06e43a: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c06e43c: mov.w 0x8c06e4be,r0
    regs->r[0] = (uint32_t)(1292);
    // 0x8c06e43e: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    regs->cycles += 5;
L_8c06e440:
    // block 0x8c06e440 fp mode pr=? sz=?
    // 0x8c06e440: mov.l @(56,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c06e442: mov.w 0x8c06e4c0,r0
    regs->r[0] = (uint32_t)(247);
    // 0x8c06e444: mov.b @(r0,r6),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[6] + regs->r[0]))));
    // 0x8c06e446: mov.l @(48,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e448: mov.w 0x8c06e4c2,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c06e44a: mov.w @(r0,r5),r5
    regs->r[5] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[5] + regs->r[0]))));
    // 0x8c06e44c: mov.l @(56,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c06e44e: mov.w 0x8c06e4c4,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c06e450: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c06e452: mov.l 0x8c06e4cc,r3
    regs->r[3] = 0x8c0bc976u;
    // 0x8c06e454: jsr @r3
    regs->cycles += 12;
    {
        regs->pr = 0x8c06e458u;
        // 0x8c06e456: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0bc976u, regs);
        }
    }
L_8c06e458:;
    // 0x8c06e458: mov.l r0,@(36,r15)
    hal_mem_write32(regs->r[15] + 36u, regs->r[0]);
    // 0x8c06e45a: mov.l @r0,r3
    regs->r[3] = hal_mem_read32(regs->r[0]);
    // 0x8c06e45c: mov.l r3,@(32,r15)
    hal_mem_write32(regs->r[15] + 32u, regs->r[3]);
    // 0x8c06e45e: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c06e460: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c06e462: extu.w r2,r2
    regs->r[2] = regs->r[2] & 0xffffu;
    // 0x8c06e464: mov.l @(32,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 32u);
    // 0x8c06e466: cmp/hs r3,r2
    regs->t = regs->r[2] >= regs->r[3];
    // 0x8c06e468: bt 0x8c06e49a
    regs->cycles += 9;
    if (regs->t) { regs->cycles += 1; goto L_8c06e49a; }
L_8c06e46a:
    // block 0x8c06e46a fp mode pr=? sz=?
    // 0x8c06e46a: mov.l @(36,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 36u);
    // 0x8c06e46c: add #4,r1
    regs->r[1] += (uint32_t)(4);
    // 0x8c06e46e: mov.l r1,@(36,r15)
    hal_mem_write32(regs->r[15] + 36u, regs->r[1]);
    // 0x8c06e470: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c06e472: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c06e474: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c06e476: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c06e478: mov.l @(36,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 36u);
    // 0x8c06e47a: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c06e47c: mov.l r2,@(36,r15)
    hal_mem_write32(regs->r[15] + 36u, regs->r[2]);
    // 0x8c06e47e: mov.l @(36,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 36u);
    // 0x8c06e480: add #1,r3
    regs->r[3] += (uint32_t)(1);
    // 0x8c06e482: mov.l r3,@(36,r15)
    hal_mem_write32(regs->r[15] + 36u, regs->r[3]);
    // 0x8c06e484: add #-1,r3
    regs->r[3] += (uint32_t)((-1));
    // 0x8c06e486: mov.b @r3,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[3]))));
    // 0x8c06e488: mov #41,r0
    regs->r[0] = (uint32_t)(41);
    // 0x8c06e48a: mov.b r2,@(r0,r15)
    hal_mem_write8(regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]));
    // 0x8c06e48c: mov.l @(36,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 36u);
    // 0x8c06e48e: add #1,r3
    regs->r[3] += (uint32_t)(1);
    // 0x8c06e490: mov.l r3,@(36,r15)
    hal_mem_write32(regs->r[15] + 36u, regs->r[3]);
    // 0x8c06e492: add #-1,r3
    regs->r[3] += (uint32_t)((-1));
    // 0x8c06e494: mov.b @r3,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[3]))));
    // 0x8c06e496: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c06e498: mov.b r2,@(r0,r15)
    hal_mem_write8(regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]));
    regs->cycles += 24;
L_8c06e49a:
    // block 0x8c06e49a fp mode pr=? sz=?
    // 0x8c06e49a: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e49c: mov.l 0x8c06e4d0,r2
    regs->r[2] = 0x01000000u;
    // 0x8c06e49e: mov.w 0x8c06e4c6,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c06e4a0: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e4a2: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c06e4a4: mov.l r1,@r15
    hal_mem_write32(regs->r[15], regs->r[1]);
    // 0x8c06e4a6: mov.l @(52,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e4a8: mov #41,r0
    regs->r[0] = (uint32_t)(41);
    // 0x8c06e4aa: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + regs->r[0]))));
    // 0x8c06e4ac: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c06e4ae: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c06e4b0: mov.l 0x8c06e4d4,r0
    regs->r[0] = 0x8c1294f4u;
    // 0x8c06e4b2: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c06e4b4: mov.l 0x8c06e4d8,r3
    regs->r[3] = 0x8c079b32u;
    // 0x8c06e4b6: jsr @r3
    regs->cycles += 16;
    {
        regs->pr = 0x8c06e4bau;
        // 0x8c06e4b8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c079b32u, regs);
        }
    }
L_8c06e4ba:;
    // 0x8c06e4ba: bra 0x8c06e4dc
    regs->cycles += 2;
    {
        // 0x8c06e4bc: nop (delay slot)
        goto L_8c06e4dc;
    }
L_8c06e4dc:
    // block 0x8c06e4dc fp mode pr=? sz=?
    // 0x8c06e4dc: mov.l @(44,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 44u);
    // 0x8c06e4de: mov.l @(44,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 44u);
    // 0x8c06e4e0: mov.w 0x8c06e58a,r1
    regs->r[1] = (uint32_t)(139);
    // 0x8c06e4e2: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c06e4e4: or #63,r0
    regs->r[0] |= 63u;
    // 0x8c06e4e6: mov.w 0x8c06e58a,r3
    regs->r[3] = (uint32_t)(139);
    // 0x8c06e4e8: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c06e4ea: mov.b r0,@r3
    hal_mem_write8(regs->r[3], (uint8_t)(regs->r[0]));
    // 0x8c06e4ec: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c06e4ee: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + regs->r[0]))));
    // 0x8c06e4f0: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c06e4f2: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c06e4f4: mov.l 0x8c06e5a4,r0
    regs->r[0] = 0x8c12950cu;
    // 0x8c06e4f6: mov.l @(r0,r2),r3
    regs->r[3] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c06e4f8: mov.l @(52,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e4fa: jsr @r3
    regs->cycles += 17;
    {
        const uint32_t target = regs->r[3];
        regs->pr = 0x8c06e4feu;
        // 0x8c06e4fc: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, target, regs);
        }
    }
L_8c06e4fe:;
    // 0x8c06e4fe: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c06e500: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c06e502: bt 0x8c06e524
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c06e524; }
L_8c06e504:
    // block 0x8c06e504 fp mode pr=? sz=?
    // 0x8c06e504: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e506: mov.l 0x8c06e5a8,r2
    regs->r[2] = 0x01000000u;
    // 0x8c06e508: mov.w 0x8c06e58c,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c06e50a: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e50c: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c06e50e: mov.l r1,@r15
    hal_mem_write32(regs->r[15], regs->r[1]);
    // 0x8c06e510: tst r1,r1
    regs->t = (regs->r[1] & regs->r[1]) == 0;
    // 0x8c06e512: bf 0x8c06e524
    regs->cycles += 8;
    if (!regs->t) { regs->cycles += 1; goto L_8c06e524; }
L_8c06e514:
    // block 0x8c06e514 fp mode pr=? sz=?
    // 0x8c06e514: mov.l @(56,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c06e516: mov.w 0x8c06e58e,r1
    regs->r[1] = (uint32_t)((-513));
    // 0x8c06e518: mov.w 0x8c06e590,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c06e51a: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e51c: and r1,r0
    regs->r[0] &= regs->r[1];
    // 0x8c06e51e: mov.w 0x8c06e590,r2
    regs->r[2] = (uint32_t)(1176);
    // 0x8c06e520: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c06e522: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    regs->cycles += 8;
L_8c06e524:
    // block 0x8c06e524 fp mode pr=? sz=?
    // 0x8c06e524: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e526: mov.l @(48,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e528: mov.w 0x8c06e592,r0
    regs->r[0] = (uint32_t)(236);
    // 0x8c06e52a: mov.w @(r0,r2),r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + regs->r[0]))));
    // 0x8c06e52c: mov.w 0x8c06e594,r0
    regs->r[0] = (uint32_t)(238);
    // 0x8c06e52e: mov.w r1,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c06e530: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e532: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c06e534: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c06e536: mov.w 0x8c06e592,r0
    regs->r[0] = (uint32_t)(236);
    // 0x8c06e538: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c06e53a: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e53c: mov.l 0x8c06e5ac,r2
    regs->r[2] = 0x0000ffffu;
    // 0x8c06e53e: mov.w 0x8c06e596,r0
    regs->r[0] = (uint32_t)(240);
    // 0x8c06e540: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c06e542: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e544: mov.l 0x8c06e5ac,r2
    regs->r[2] = 0x0000ffffu;
    // 0x8c06e546: mov.w 0x8c06e598,r0
    regs->r[0] = (uint32_t)(242);
    // 0x8c06e548: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c06e54a: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e54c: mov.l 0x8c06e5ac,r2
    regs->r[2] = 0x0000ffffu;
    // 0x8c06e54e: mov.w 0x8c06e59a,r0
    regs->r[0] = (uint32_t)(244);
    // 0x8c06e550: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c06e552: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e554: mov.w 0x8c06e590,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c06e556: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e558: or #32,r0
    regs->r[0] |= 32u;
    // 0x8c06e55a: mov.w 0x8c06e590,r1
    regs->r[1] = (uint32_t)(1176);
    // 0x8c06e55c: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c06e55e: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c06e560: mov #1,r3
    regs->r[3] = (uint32_t)(1);
    // 0x8c06e562: mov.l r3,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->r[3]);
    // 0x8c06e564: mov.l @(52,r15),r7
    regs->r[7] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e566: mov.w 0x8c06e592,r0
    regs->r[0] = (uint32_t)(236);
    // 0x8c06e568: mov.w @(r0,r7),r7
    regs->r[7] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[7] + regs->r[0]))));
    // 0x8c06e56a: mov.l @(52,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e56c: mov.w 0x8c06e59c,r0
    regs->r[0] = (uint32_t)(247);
    // 0x8c06e56e: mov.b @(r0,r6),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[6] + regs->r[0]))));
    // 0x8c06e570: mov.l @(52,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e572: mov.w 0x8c06e59e,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c06e574: mov.w @(r0,r5),r5
    regs->r[5] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[5] + regs->r[0]))));
    // 0x8c06e576: mov.l @(52,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e578: mov.w 0x8c06e5a0,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c06e57a: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c06e57c: mov.l 0x8c06e5b0,r2
    regs->r[2] = 0x8c0bd116u;
    // 0x8c06e57e: jsr @r2
    regs->cycles += 47;
    {
        regs->pr = 0x8c06e582u;
        // 0x8c06e580: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0bd116u, regs);
        }
    }
L_8c06e582:;
    // 0x8c06e582: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c06e584: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c06e586: bra 0x8c06e5b4
    regs->cycles += 4;
    {
        // 0x8c06e588: nop (delay slot)
        goto L_8c06e5b4;
    }
L_8c06e5b4:
    // block 0x8c06e5b4 fp mode pr=? sz=?
    // 0x8c06e5b4: mov.w r0,@(14,r15)
    hal_mem_write16(regs->r[15] + 14u, (uint16_t)(regs->r[0]));
    // 0x8c06e5b6: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e5b8: mov.w 0x8c06e67e,r8
    regs->r[8] = (uint32_t)(1242);
    // 0x8c06e5ba: add r3,r8
    regs->r[8] += regs->r[3];
    // 0x8c06e5bc: mov #10,r6
    regs->r[6] = (uint32_t)(10);
    // 0x8c06e5be: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c06e5c0: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c06e5c2: mov.l @(48,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e5c4: mov.w 0x8c06e680,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c06e5c6: mov.w @(r0,r4),r4
    regs->r[4] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[4] + regs->r[0]))));
    // 0x8c06e5c8: mov.l 0x8c06e694,r3
    regs->r[3] = 0x8c0bcfeeu;
    // 0x8c06e5ca: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c06e5ceu;
        // 0x8c06e5cc: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0bcfeeu, regs);
        }
    }
L_8c06e5ce:;
    // 0x8c06e5ce: mov.w @r8,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[8]))));
    // 0x8c06e5d0: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c06e5d2: mov.w r2,@r8
    hal_mem_write16(regs->r[8], (uint16_t)(regs->r[2]));
    // 0x8c06e5d4: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c06e5d6: mov.w 0x8c06e67e,r8
    regs->r[8] = (uint32_t)(1242);
    // 0x8c06e5d8: add r3,r8
    regs->r[8] += regs->r[3];
    // 0x8c06e5da: mov #12,r6
    regs->r[6] = (uint32_t)(12);
    // 0x8c06e5dc: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c06e5de: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c06e5e0: mov.l @(48,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e5e2: mov.w 0x8c06e680,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c06e5e4: mov.w @(r0,r4),r4
    regs->r[4] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[4] + regs->r[0]))));
    // 0x8c06e5e6: mov.l 0x8c06e694,r3
    regs->r[3] = 0x8c0bcfeeu;
    // 0x8c06e5e8: jsr @r3
    regs->cycles += 15;
    {
        regs->pr = 0x8c06e5ecu;
        // 0x8c06e5ea: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0bcfeeu, regs);
        }
    }
L_8c06e5ec:;
    // 0x8c06e5ec: mov.w @r8,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[8]))));
    // 0x8c06e5ee: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c06e5f0: mov.w r2,@r8
    hal_mem_write16(regs->r[8], (uint16_t)(regs->r[2]));
    // 0x8c06e5f2: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c06e5f4: mov.l r3,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->r[3]);
    // 0x8c06e5f6: mov.l @(52,r15),r7
    regs->r[7] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e5f8: mov.w 0x8c06e682,r0
    regs->r[0] = (uint32_t)(236);
    // 0x8c06e5fa: mov.w @(r0,r7),r7
    regs->r[7] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[7] + regs->r[0]))));
    // 0x8c06e5fc: mov.l @(52,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e5fe: mov.w 0x8c06e684,r0
    regs->r[0] = (uint32_t)(247);
    // 0x8c06e600: mov.b @(r0,r6),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[6] + regs->r[0]))));
    // 0x8c06e602: mov.l @(52,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e604: mov.w 0x8c06e680,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c06e606: mov.w @(r0,r5),r5
    regs->r[5] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[5] + regs->r[0]))));
    // 0x8c06e608: mov.l @(52,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c06e60a: mov.w 0x8c06e686,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c06e60c: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c06e60e: mov.l 0x8c06e698,r2
    regs->r[2] = 0x8c0bd116u;
    // 0x8c06e610: jsr @r2
    regs->cycles += 20;
    {
        regs->pr = 0x8c06e614u;
        // 0x8c06e612: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0bd116u, regs);
        }
    }
L_8c06e614:;
    // 0x8c06e614: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c06e616: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c06e618: add #17,r1
    regs->r[1] += (uint32_t)(17);
    // 0x8c06e61a: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c06e61c: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e61e: mov.w 0x8c06e688,r2
    regs->r[2] = (uint32_t)((-3073));
    // 0x8c06e620: mov.w 0x8c06e68a,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c06e622: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e624: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c06e626: mov.w 0x8c06e68a,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c06e628: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c06e62a: mov #17,r0
    regs->r[0] = (uint32_t)(17);
    // 0x8c06e62c: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + regs->r[0]))));
    // 0x8c06e62e: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c06e630: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c06e632: bt 0x8c06e644
    regs->cycles += 16;
    if (regs->t) { regs->cycles += 1; goto L_8c06e644; }
L_8c06e634:
    // block 0x8c06e634 fp mode pr=? sz=?
    // 0x8c06e634: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e636: mov.w 0x8c06e68c,r1
    regs->r[1] = (uint32_t)(1024);
    // 0x8c06e638: mov.w 0x8c06e68a,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c06e63a: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e63c: or r1,r0
    regs->r[0] |= regs->r[1];
    // 0x8c06e63e: mov.w 0x8c06e68a,r2
    regs->r[2] = (uint32_t)(1180);
    // 0x8c06e640: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c06e642: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    regs->cycles += 8;
L_8c06e644:
    // block 0x8c06e644 fp mode pr=? sz=?
    // 0x8c06e644: mov #17,r0
    regs->r[0] = (uint32_t)(17);
    // 0x8c06e646: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + regs->r[0]))));
    // 0x8c06e648: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c06e64a: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c06e64c: bt 0x8c06e65c
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c06e65c; }
L_8c06e64e:
    // block 0x8c06e64e fp mode pr=? sz=?
    // 0x8c06e64e: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e650: mov.w 0x8c06e68e,r2
    regs->r[2] = (uint32_t)(2048);
    // 0x8c06e652: mov.w 0x8c06e68a,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c06e654: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e656: or r2,r1
    regs->r[1] |= regs->r[2];
    // 0x8c06e658: mov.w 0x8c06e68a,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c06e65a: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 7;
L_8c06e65c:
    // block 0x8c06e65c fp mode pr=? sz=?
    // 0x8c06e65c: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e65e: mov #17,r0
    regs->r[0] = (uint32_t)(17);
    // 0x8c06e660: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + regs->r[0]))));
    // 0x8c06e662: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c06e664: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c06e666: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c06e668: shlr r0
    regs->t = regs->r[0] & 1u; regs->r[0] >>= 1;
    // 0x8c06e66a: and #7,r0
    regs->r[0] &= 7u;
    // 0x8c06e66c: mov.w 0x8c06e690,r1
    regs->r[1] = (uint32_t)(1258);
    // 0x8c06e66e: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c06e670: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c06e672: mov #17,r0
    regs->r[0] = (uint32_t)(17);
    // 0x8c06e674: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + regs->r[0]))));
    // 0x8c06e676: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c06e678: tst #8,r0
    regs->t = (regs->r[0] & 8u) == 0;
    // 0x8c06e67a: bra 0x8c06e69c
    regs->cycles += 17;
    {
        // 0x8c06e67c: nop (delay slot)
        goto L_8c06e69c;
    }
L_8c06e69c:
    // block 0x8c06e69c fp mode pr=? sz=?
    // 0x8c06e69c: bt 0x8c06e6b0
    regs->cycles += 1;
    if (regs->t) { regs->cycles += 1; goto L_8c06e6b0; }
L_8c06e69e:
    // block 0x8c06e69e fp mode pr=? sz=?
    // 0x8c06e69e: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e6a0: mov.w 0x8c06e720,r0
    regs->r[0] = (uint32_t)(1168);
    // 0x8c06e6a2: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e6a4: or #1,r0
    regs->r[0] |= 1u;
    // 0x8c06e6a6: mov.w 0x8c06e720,r1
    regs->r[1] = (uint32_t)(1168);
    // 0x8c06e6a8: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c06e6aa: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c06e6ac: bra 0x8c06e6be
    regs->cycles += 9;
    {
        // 0x8c06e6ae: nop (delay slot)
        goto L_8c06e6be;
    }
L_8c06e6b0:
    // block 0x8c06e6b0 fp mode pr=? sz=?
    // 0x8c06e6b0: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e6b2: mov #-2,r2
    regs->r[2] = (uint32_t)((-2));
    // 0x8c06e6b4: mov.w 0x8c06e720,r0
    regs->r[0] = (uint32_t)(1168);
    // 0x8c06e6b6: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e6b8: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c06e6ba: mov.w 0x8c06e720,r0
    regs->r[0] = (uint32_t)(1168);
    // 0x8c06e6bc: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 7;
L_8c06e6be:
    // block 0x8c06e6be fp mode pr=? sz=?
    // 0x8c06e6be: mov.l @(48,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e6c0: mov.w 0x8c06e722,r0
    regs->r[0] = (uint32_t)(236);
    // 0x8c06e6c2: mov.w @(r0,r6),r6
    regs->r[6] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[6] + regs->r[0]))));
    // 0x8c06e6c4: mov.l @(48,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e6c6: mov.w 0x8c06e724,r0
    regs->r[0] = (uint32_t)(247);
    // 0x8c06e6c8: mov.b @(r0,r5),r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[5] + regs->r[0]))));
    // 0x8c06e6ca: mov.l @(48,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e6cc: mov.w 0x8c06e726,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c06e6ce: mov.w @(r0,r4),r4
    regs->r[4] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[4] + regs->r[0]))));
    // 0x8c06e6d0: extu.w r4,r4
    regs->r[4] = regs->r[4] & 0xffffu;
    // 0x8c06e6d2: mov.l 0x8c06e728,r3
    regs->r[3] = 0x8c0b6388u;
    // 0x8c06e6d4: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c06e6d8u;
        // 0x8c06e6d6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0b6388u, regs);
        }
    }
L_8c06e6d8:;
    // 0x8c06e6d8: mov.b r0,@(7,r15)
    hal_mem_write8(regs->r[15] + 7u, (uint8_t)(regs->r[0]));
    // 0x8c06e6da: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c06e6dc: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c06e6de: bt 0x8c06e6fc
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c06e6fc; }
L_8c06e6e0:
    // block 0x8c06e6e0 fp mode pr=? sz=?
    // 0x8c06e6e0: cmp/eq #16,r0
    regs->t = regs->r[0] == (uint32_t)(16);
    // 0x8c06e6e2: bt 0x8c06e6fc
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c06e6fc; }
L_8c06e6e4:
    // block 0x8c06e6e4 fp mode pr=? sz=?
    // 0x8c06e6e4: cmp/eq #32,r0
    regs->t = regs->r[0] == (uint32_t)(32);
    // 0x8c06e6e6: bt 0x8c06e70e
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c06e70e; }
L_8c06e6e8:
    // block 0x8c06e6e8 fp mode pr=? sz=?
    // 0x8c06e6e8: cmp/eq #48,r0
    regs->t = regs->r[0] == (uint32_t)(48);
    // 0x8c06e6ea: bt 0x8c06e70e
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c06e70e; }
L_8c06e6ec:
    // block 0x8c06e6ec fp mode pr=? sz=?
    // 0x8c06e6ec: cmp/eq #64,r0
    regs->t = regs->r[0] == (uint32_t)(64);
    // 0x8c06e6ee: bt 0x8c06e70e
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c06e70e; }
L_8c06e6f0:
    // block 0x8c06e6f0 fp mode pr=? sz=?
    // 0x8c06e6f0: cmp/eq #80,r0
    regs->t = regs->r[0] == (uint32_t)(80);
    // 0x8c06e6f2: bt 0x8c06e70e
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c06e70e; }
L_8c06e6f4:
    // block 0x8c06e6f4 fp mode pr=? sz=?
    // 0x8c06e6f4: cmp/eq #96,r0
    regs->t = regs->r[0] == (uint32_t)(96);
    // 0x8c06e6f6: bt 0x8c06e70e
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c06e70e; }
L_8c06e6f8:
    // block 0x8c06e6f8 fp mode pr=? sz=?
    // 0x8c06e6f8: bra 0x8c06e72c
    regs->cycles += 2;
    {
        // 0x8c06e6fa: nop (delay slot)
        goto L_8c06e72c;
    }
L_8c06e6fc:
    // block 0x8c06e6fc fp mode pr=? sz=?
    // 0x8c06e6fc: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e6fe: mov #-3,r2
    regs->r[2] = (uint32_t)((-3));
    // 0x8c06e700: mov.w 0x8c06e720,r0
    regs->r[0] = (uint32_t)(1168);
    // 0x8c06e702: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e704: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c06e706: mov.w 0x8c06e720,r0
    regs->r[0] = (uint32_t)(1168);
    // 0x8c06e708: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c06e70a: bra 0x8c06e72c
    regs->cycles += 9;
    {
        // 0x8c06e70c: nop (delay slot)
        goto L_8c06e72c;
    }
L_8c06e70e:
    // block 0x8c06e70e fp mode pr=? sz=?
    // 0x8c06e70e: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e710: mov.w 0x8c06e720,r0
    regs->r[0] = (uint32_t)(1168);
    // 0x8c06e712: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c06e714: or #2,r0
    regs->r[0] |= 2u;
    // 0x8c06e716: mov.w 0x8c06e720,r1
    regs->r[1] = (uint32_t)(1168);
    // 0x8c06e718: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c06e71a: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c06e71c: bra 0x8c06e72c
    regs->cycles += 9;
    {
        // 0x8c06e71e: nop (delay slot)
        goto L_8c06e72c;
    }
L_8c06e72c:
    // block 0x8c06e72c fp mode pr=? sz=?
    // 0x8c06e72c: mov.l @(48,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e72e: mov.b @(7,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 7u))));
    // 0x8c06e730: mov.w 0x8c06e776,r1
    regs->r[1] = (uint32_t)(1004);
    // 0x8c06e732: add r2,r1
    regs->r[1] += regs->r[2];
    // 0x8c06e734: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c06e736: mov #14,r6
    regs->r[6] = (uint32_t)(14);
    // 0x8c06e738: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c06e73a: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c06e73c: mov.l @(48,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e73e: mov.w 0x8c06e778,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c06e740: mov.w @(r0,r4),r4
    regs->r[4] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[4] + regs->r[0]))));
    // 0x8c06e742: mov.l 0x8c06e77c,r3
    regs->r[3] = 0x8c0bcfeeu;
    // 0x8c06e744: jsr @r3
    regs->cycles += 14;
    {
        regs->pr = 0x8c06e748u;
        // 0x8c06e746: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0bcfeeu, regs);
        }
    }
L_8c06e748:;
    // 0x8c06e748: mov #100,r5
    regs->r[5] = (uint32_t)(100);
    // 0x8c06e74a: muls.w r5,r0
    regs->macl = (uint32_t)((int32_t)((int16_t)(regs->r[0])) * (int32_t)((int16_t)(regs->r[5])));
    // 0x8c06e74c: sts macl,r5
    regs->r[5] = regs->macl;
    // 0x8c06e74e: mov.l @(48,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c06e750: mov.w 0x8c06e77a,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c06e752: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c06e754: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c06e756: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c06e758: shlr2 r4
    regs->r[4] >>= 2;
    // 0x8c06e75a: mov.l 0x8c06e780,r2
    regs->r[2] = 0x8c0a5e94u;
    // 0x8c06e75c: jsr @r2
    regs->cycles += 12;
    {
        regs->pr = 0x8c06e760u;
        // 0x8c06e75e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a5e94u, regs);
        }
    }
L_8c06e760:;
    // 0x8c06e760: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c06e762: mov.w @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c06e764: mov.l @(56,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c06e766: mov.l 0x8c06e784,r3
    regs->r[3] = 0x8c079176u;
    // 0x8c06e768: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c06e76cu;
        // 0x8c06e76a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c079176u, regs);
        }
    }
L_8c06e76c:;
    // 0x8c06e76c: add #60,r15
    regs->r[15] += (uint32_t)(60);
    // 0x8c06e76e: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    // 0x8c06e770: mov.l @r15+,r8
    regs->r[8] = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C076870: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c076870(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c076870:
    // block 0x8c076870 fp mode pr=? sz=?
    // 0x8c076870: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c076872: add #-4,r15
    regs->r[15] += (uint32_t)((-4));
    // 0x8c076874: mov.l r4,@r15
    hal_mem_write32(regs->r[15], regs->r[4]);
    // 0x8c076876: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c076878: mov.l 0x8c076920,r2
    regs->r[2] = 0xbfffffffu;
    // 0x8c07687a: mov.w 0x8c076914,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c07687c: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07687e: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c076880: mov.w 0x8c076914,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c076882: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c076884: mov.l @r15,r0
    regs->r[0] = hal_mem_read32(regs->r[15]);
    // 0x8c076886: mov.w 0x8c076914,r1
    regs->r[1] = (uint32_t)(1176);
    // 0x8c076888: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c07688a: tst #32,r0
    regs->t = (regs->r[0] & 32u) == 0;
    // 0x8c07688c: bt 0x8c07689e
    regs->cycles += 15;
    if (regs->t) { regs->cycles += 1; goto L_8c07689e; }
L_8c07688e:
    // block 0x8c07688e fp mode pr=? sz=?
    // 0x8c07688e: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c076890: mov.l 0x8c076924,r0
    regs->r[0] = 0x40000000u;
    // 0x8c076892: mov.w 0x8c076914,r2
    regs->r[2] = (uint32_t)(1176);
    // 0x8c076894: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c076896: mov.l @r2,r2
    regs->r[2] = hal_mem_read32(regs->r[2]);
    // 0x8c076898: or r0,r2
    regs->r[2] |= regs->r[0];
    // 0x8c07689a: mov.w 0x8c076914,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c07689c: mov.l r2,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[2]);
    regs->cycles += 8;
L_8c07689e:
    // block 0x8c07689e fp mode pr=? sz=?
    // 0x8c07689e: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0768a0: mov.l 0x8c076928,r2
    regs->r[2] = 0x7fffffffu;
    // 0x8c0768a2: mov.w 0x8c076914,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0768a4: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0768a6: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0768a8: mov.w 0x8c076914,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0768aa: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c0768ac: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0768ae: mov #-33,r1
    regs->r[1] = (uint32_t)((-33));
    // 0x8c0768b0: mov.w 0x8c076914,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0768b2: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0768b4: and r1,r0
    regs->r[0] &= regs->r[1];
    // 0x8c0768b6: mov.w 0x8c076914,r2
    regs->r[2] = (uint32_t)(1176);
    // 0x8c0768b8: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0768ba: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    // 0x8c0768bc: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0768be: mov #-65,r2
    regs->r[2] = (uint32_t)((-65));
    // 0x8c0768c0: mov.w 0x8c076914,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0768c2: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0768c4: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c0768c6: mov.w 0x8c076914,r1
    regs->r[1] = (uint32_t)(1176);
    // 0x8c0768c8: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0768ca: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c0768cc: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0768ce: mov.w 0x8c076916,r1
    regs->r[1] = (uint32_t)((-129));
    // 0x8c0768d0: mov.w 0x8c076914,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0768d2: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0768d4: and r1,r0
    regs->r[0] &= regs->r[1];
    // 0x8c0768d6: mov.w 0x8c076914,r2
    regs->r[2] = (uint32_t)(1176);
    // 0x8c0768d8: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0768da: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    // 0x8c0768dc: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0768de: mov.l 0x8c07692c,r2
    regs->r[2] = 0xfbffffffu;
    // 0x8c0768e0: mov.w 0x8c076918,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c0768e2: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0768e4: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c0768e6: mov.w 0x8c076918,r1
    regs->r[1] = (uint32_t)(1180);
    // 0x8c0768e8: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0768ea: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c0768ec: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0768ee: mov.l @r15,r1
    regs->r[1] = hal_mem_read32(regs->r[15]);
    // 0x8c0768f0: mov.w 0x8c07691a,r0
    regs->r[0] = (uint32_t)(658);
    // 0x8c0768f2: mov.w @(r0,r1),r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1] + regs->r[0]))));
    // 0x8c0768f4: mov.w 0x8c07691c,r0
    regs->r[0] = (uint32_t)(660);
    // 0x8c0768f6: mov.w r1,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c0768f8: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0768fa: mov.l 0x8c076930,r1
    regs->r[1] = 0xff7bffffu;
    // 0x8c0768fc: mov.w 0x8c07691e,r0
    regs->r[0] = (uint32_t)(1172);
    // 0x8c0768fe: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c076900: and r1,r0
    regs->r[0] &= regs->r[1];
    // 0x8c076902: mov.w 0x8c07691e,r2
    regs->r[2] = (uint32_t)(1172);
    // 0x8c076904: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c076906: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    // 0x8c076908: bra 0x8c07690c
    regs->cycles += 55;
    {
        // 0x8c07690a: nop (delay slot)
        goto L_8c07690c;
    }
L_8c07690c:
    // block 0x8c07690c fp mode pr=? sz=?
    // 0x8c07690c: bra 0x8c076910
    regs->cycles += 2;
    {
        // 0x8c07690e: nop (delay slot)
        goto L_8c076910;
    }
L_8c076910:
    // block 0x8c076910 fp mode pr=? sz=?
    // 0x8c076910: bra 0x8c076934
    regs->cycles += 2;
    {
        // 0x8c076912: nop (delay slot)
        goto L_8c076934;
    }
L_8c076934:
    // block 0x8c076934 fp mode pr=? sz=?
    // 0x8c076934: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c076936: bsr 0x8c0773f8
    regs->cycles += 3;
    {
        regs->pr = 0x8c07693au;
        // 0x8c076938: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0773f8u, regs);
        }
    }
L_8c07693a:;
    // 0x8c07693a: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c07693c: bsr 0x8c076eac
    regs->cycles += 3;
    {
        regs->pr = 0x8c076940u;
        // 0x8c07693e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c076eacu, regs);
        }
    }
L_8c076940:;
    // 0x8c076940: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c076942: bsr 0x8c076ede
    regs->cycles += 3;
    {
        regs->pr = 0x8c076946u;
        // 0x8c076944: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c076edeu, regs);
        }
    }
L_8c076946:;
    // 0x8c076946: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c076948: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c07694a: mov.w 0x8c0769ea,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c07694c: mov.w 0x8c0769ec,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c07694e: mov.l @(r0,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c076950: or r1,r3
    regs->r[3] |= regs->r[1];
    // 0x8c076952: mov.w 0x8c0769ec,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c076954: mov.l r3,@(r0,r2)
    hal_mem_write32(regs->r[2] + regs->r[0], regs->r[3]);
    // 0x8c076956: mov.l 0x8c0769f8,r3
    regs->r[3] = 0x00010100u;
    // 0x8c076958: mov.l 0x8c0769fc,r1
    regs->r[1] = 0x8c35bf24u;
    // 0x8c07695a: mov.l @r1,r2
    regs->r[2] = hal_mem_read32(regs->r[1]);
    // 0x8c07695c: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c07695e: bf 0x8c07697a
    regs->cycles += 13;
    if (!regs->t) { regs->cycles += 1; goto L_8c07697a; }
L_8c076960:
    // block 0x8c076960 fp mode pr=? sz=?
    // 0x8c076960: mov.l 0x8c0769fc,r2
    regs->r[2] = 0x8c35bf24u;
    // 0x8c076962: mov.l @r2,r0
    regs->r[0] = hal_mem_read32(regs->r[2]);
    // 0x8c076964: tst #4,r0
    regs->t = (regs->r[0] & 4u) == 0;
    // 0x8c076966: bt 0x8c07697a
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07697a; }
L_8c076968:
    // block 0x8c076968 fp mode pr=? sz=?
    // 0x8c076968: mov.l @r15,r1
    regs->r[1] = hal_mem_read32(regs->r[15]);
    // 0x8c07696a: mov.l @r15,r0
    regs->r[0] = hal_mem_read32(regs->r[15]);
    // 0x8c07696c: mov.w 0x8c0769ee,r3
    regs->r[3] = (uint32_t)((-257));
    // 0x8c07696e: mov.w 0x8c0769ec,r2
    regs->r[2] = (uint32_t)(1180);
    // 0x8c076970: mov.l @(r0,r2),r0
    regs->r[0] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c076972: and r3,r0
    regs->r[0] &= regs->r[3];
    // 0x8c076974: mov.w 0x8c0769ec,r2
    regs->r[2] = (uint32_t)(1180);
    // 0x8c076976: add r1,r2
    regs->r[2] += regs->r[1];
    // 0x8c076978: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    regs->cycles += 9;
L_8c07697a:
    // block 0x8c07697a fp mode pr=? sz=?
    // 0x8c07697a: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c07697c: mov.l 0x8c076a00,r2
    regs->r[2] = 0xf7ffffffu;
    // 0x8c07697e: mov.w 0x8c0769ec,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c076980: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c076982: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c076984: mov.w 0x8c0769ec,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c076986: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c076988: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c07698a: mov.l 0x8c076a04,r1
    regs->r[1] = 0x08000000u;
    // 0x8c07698c: mov.w 0x8c0769f0,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c07698e: mov.l @(r0,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c076990: tst r1,r3
    regs->t = (regs->r[3] & regs->r[1]) == 0;
    // 0x8c076992: bt 0x8c0769a0
    regs->cycles += 13;
    if (regs->t) { regs->cycles += 1; goto L_8c0769a0; }
L_8c076994:
    // block 0x8c076994 fp mode pr=? sz=?
    // 0x8c076994: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c076996: mov.w 0x8c0769ec,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c076998: mov.l @(r0,r3),r2
    regs->r[2] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07699a: or r1,r2
    regs->r[2] |= regs->r[1];
    // 0x8c07699c: mov.w 0x8c0769ec,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c07699e: mov.l r2,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[2]);
    regs->cycles += 6;
L_8c0769a0:
    // block 0x8c0769a0 fp mode pr=? sz=?
    // 0x8c0769a0: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c0769a2: mov.l 0x8c076a08,r3
    regs->r[3] = 0x8c0a4a78u;
    // 0x8c0769a4: jsr @r3
    regs->cycles += 4;
    {
        regs->pr = 0x8c0769a8u;
        // 0x8c0769a6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a4a78u, regs);
        }
    }
L_8c0769a8:;
    // 0x8c0769a8: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c0769aa: mov.w 0x8c0769f2,r3
    regs->r[3] = (uint32_t)(1156);
    // 0x8c0769ac: add r3,r4
    regs->r[4] += regs->r[3];
    // 0x8c0769ae: mov.l 0x8c076a0c,r2
    regs->r[2] = 0x8c09eb60u;
    // 0x8c0769b0: jsr @r2
    regs->cycles += 6;
    {
        regs->pr = 0x8c0769b4u;
        // 0x8c0769b2: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c09eb60u, regs);
        }
    }
L_8c0769b4:;
    // 0x8c0769b4: mov.l 0x8c076a10,r3
    regs->r[3] = 0x8c07cbd8u;
    // 0x8c0769b6: jsr @r3
    regs->cycles += 3;
    {
        regs->pr = 0x8c0769bau;
        // 0x8c0769b8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07cbd8u, regs);
        }
    }
L_8c0769ba:;
    // 0x8c0769ba: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c0769bc: mov.l 0x8c076a14,r3
    regs->r[3] = 0x000db600u;
    // 0x8c0769be: mov.w 0x8c0769f4,r0
    regs->r[0] = (uint32_t)(624);
    // 0x8c0769c0: mov.l @(r0,r2),r1
    regs->r[1] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c0769c2: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c0769c4: bf 0x8c0769d0
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c0769d0; }
L_8c0769c6:
    // block 0x8c0769c6 fp mode pr=? sz=?
    // 0x8c0769c6: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c0769c8: mov.w 0x8c0769f6,r0
    regs->r[0] = (uint32_t)(1282);
    // 0x8c0769ca: mov.w @(r0,r2),r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + regs->r[0]))));
    // 0x8c0769cc: add #-1,r1
    regs->r[1] += (uint32_t)((-1));
    // 0x8c0769ce: mov.w r1,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[1]));
    regs->cycles += 5;
L_8c0769d0:
    // block 0x8c0769d0 fp mode pr=? sz=?
    // 0x8c0769d0: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0769d2: mov.w 0x8c0769f6,r0
    regs->r[0] = (uint32_t)(1282);
    // 0x8c0769d4: mov.w @(r0,r3),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + regs->r[0]))));
    // 0x8c0769d6: cmp/pl r2
    regs->t = (int32_t)(regs->r[2]) > 0;
    // 0x8c0769d8: bt 0x8c0769e2
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0769e2; }
L_8c0769da:
    // block 0x8c0769da fp mode pr=? sz=?
    // 0x8c0769da: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c0769dc: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0769de: mov.w 0x8c0769f6,r0
    regs->r[0] = (uint32_t)(1282);
    // 0x8c0769e0: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    regs->cycles += 4;
L_8c0769e2:
    // block 0x8c0769e2 fp mode pr=? sz=?
    // 0x8c0769e2: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c0769e4: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0DC6B4: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0dc6b4(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0dc6b4:
    // block 0x8c0dc6b4 fp mode pr=? sz=?
    // 0x8c0dc6b4: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c0dc6b6: add #-24,r15
    regs->r[15] += (uint32_t)((-24));
    // 0x8c0dc6b8: mov.l r4,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[4]);
    // 0x8c0dc6ba: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0dc6bc: mov.l r3,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[3]);
    // 0x8c0dc6be: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc6c0: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0dc6c2: mov.w 0x8c0dc71c,r0
    regs->r[0] = (uint32_t)(252);
    // 0x8c0dc6c4: mov.b r3,@(r0,r2)
    hal_mem_write8(regs->r[2] + regs->r[0], (uint8_t)(regs->r[3]));
    // 0x8c0dc6c6: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc6c8: mov.l 0x8c0dc724,r2
    regs->r[2] = 0x00080000u;
    // 0x8c0dc6ca: mov.w 0x8c0dc71e,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c0dc6cc: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dc6ce: or r2,r1
    regs->r[1] |= regs->r[2];
    // 0x8c0dc6d0: mov.w 0x8c0dc71e,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c0dc6d2: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c0dc6d4: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc6d6: mov.l 0x8c0dc728,r1
    regs->r[1] = 0xdfffffffu;
    // 0x8c0dc6d8: mov.w 0x8c0dc720,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0dc6da: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dc6dc: and r1,r0
    regs->r[0] &= regs->r[1];
    // 0x8c0dc6de: mov.w 0x8c0dc720,r2
    regs->r[2] = (uint32_t)(1176);
    // 0x8c0dc6e0: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0dc6e2: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    // 0x8c0dc6e4: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc6e6: mov.l 0x8c0dc72c,r2
    regs->r[2] = 0xfc3fffffu;
    // 0x8c0dc6e8: mov.w 0x8c0dc71e,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c0dc6ea: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dc6ec: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c0dc6ee: mov.w 0x8c0dc71e,r1
    regs->r[1] = (uint32_t)(1180);
    // 0x8c0dc6f0: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0dc6f2: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c0dc6f4: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc6f6: mov #-121,r1
    regs->r[1] = (uint32_t)((-121));
    // 0x8c0dc6f8: mov.w 0x8c0dc71e,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c0dc6fa: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dc6fc: and r1,r0
    regs->r[0] &= regs->r[1];
    // 0x8c0dc6fe: mov.w 0x8c0dc71e,r2
    regs->r[2] = (uint32_t)(1180);
    // 0x8c0dc700: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0dc702: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    // 0x8c0dc704: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c0dc706: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c0dc708: mov.l @(20,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc70a: mov.w 0x8c0dc722,r3
    regs->r[3] = (uint32_t)(652);
    // 0x8c0dc70c: add r3,r4
    regs->r[4] += regs->r[3];
    // 0x8c0dc70e: mov.l 0x8c0dc730,r2
    regs->r[2] = 0x8c0cf610u;
    // 0x8c0dc710: jsr @r2
    regs->cycles += 48;
    {
        regs->pr = 0x8c0dc714u;
        // 0x8c0dc712: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0cf610u, regs);
        }
    }
L_8c0dc714:;
    // 0x8c0dc714: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0dc716: mov.l r3,@(16,r15)
    hal_mem_write32(regs->r[15] + 16u, regs->r[3]);
    // 0x8c0dc718: bra 0x8c0dc770
    regs->cycles += 4;
    {
        // 0x8c0dc71a: nop (delay slot)
        goto L_8c0dc770;
    }
L_8c0dc734:
    // block 0x8c0dc734 fp mode pr=? sz=?
    // 0x8c0dc734: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc736: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc738: mov r3,r2
    regs->r[2] = regs->r[3];
    // 0x8c0dc73a: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dc73c: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0dc73e: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dc740: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0dc742: mov.w 0x8c0dc780,r2
    regs->r[2] = (uint32_t)(668);
    // 0x8c0dc744: add r2,r1
    regs->r[1] += regs->r[2];
    // 0x8c0dc746: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c0dc748: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c0dc74a: mov #16,r1
    regs->r[1] = (uint32_t)(16);
    // 0x8c0dc74c: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0dc74e: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c0dc750: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc752: mov.l @(16,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc754: mov r1,r0
    regs->r[0] = regs->r[1];
    // 0x8c0dc756: shll2 r1
    regs->r[1] <<= 2;
    // 0x8c0dc758: add r0,r1
    regs->r[1] += regs->r[0];
    // 0x8c0dc75a: shll2 r1
    regs->r[1] <<= 2;
    // 0x8c0dc75c: shll r1
    regs->t = regs->r[1] >> 31; regs->r[1] <<= 1;
    // 0x8c0dc75e: mov.w 0x8c0dc780,r0
    regs->r[0] = (uint32_t)(668);
    // 0x8c0dc760: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c0dc762: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0dc764: mov.w 0x8c0dc782,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c0dc766: mov #29,r0
    regs->r[0] = (uint32_t)(29);
    // 0x8c0dc768: mov.b r3,@(r0,r1)
    hal_mem_write8(regs->r[1] + regs->r[0], (uint8_t)(regs->r[3]));
    // 0x8c0dc76a: mov.l @(16,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc76c: add #1,r1
    regs->r[1] += (uint32_t)(1);
    // 0x8c0dc76e: mov.l r1,@(16,r15)
    hal_mem_write32(regs->r[15] + 16u, regs->r[1]);
    regs->cycles += 30;
L_8c0dc770:
    // block 0x8c0dc770 fp mode pr=? sz=?
    // 0x8c0dc770: mov #3,r3
    regs->r[3] = (uint32_t)(3);
    // 0x8c0dc772: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc774: cmp/ge r3,r2
    regs->t = (int32_t)(regs->r[2]) >= (int32_t)(regs->r[3]);
    // 0x8c0dc776: bf 0x8c0dc734
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c0dc734u, regs); goto L_8c0dc734; }
L_8c0dc778:
    // block 0x8c0dc778 fp mode pr=? sz=?
    // 0x8c0dc778: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0dc77a: mov.l r3,@(16,r15)
    hal_mem_write32(regs->r[15] + 16u, regs->r[3]);
    // 0x8c0dc77c: bra 0x8c0dca74
    regs->cycles += 4;
    {
        // 0x8c0dc77e: nop (delay slot)
        goto L_8c0dca74;
    }
L_8c0dc784:
    // block 0x8c0dc784 fp mode pr=? sz=?
    // 0x8c0dc784: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc786: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc788: mov #1,r2
    regs->r[2] = (uint32_t)(1);
    // 0x8c0dc78a: shad r3,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[3]);
    // 0x8c0dc78c: mov.w 0x8c0dc826,r0
    regs->r[0] = (uint32_t)(248);
    // 0x8c0dc78e: mov.l @(r0,r1),r1
    regs->r[1] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c0dc790: tst r1,r2
    regs->t = (regs->r[2] & regs->r[1]) == 0;
    // 0x8c0dc792: bf 0x8c0dc798
    regs->cycles += 8;
    if (!regs->t) { regs->cycles += 1; goto L_8c0dc798; }
L_8c0dc794:
    // block 0x8c0dc794 fp mode pr=? sz=?
    // 0x8c0dc794: bra 0x8c0dca6e
    regs->cycles += 2;
    {
        // 0x8c0dc796: nop (delay slot)
        goto L_8c0dca6e;
    }
L_8c0dc798:
    // block 0x8c0dc798 fp mode pr=? sz=?
    // 0x8c0dc798: mov r3,r5
    regs->r[5] = regs->r[3];
    // 0x8c0dc79a: mov.l @(20,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc79c: bsr 0x8c0dcb04
    regs->cycles += 4;
    {
        regs->pr = 0x8c0dc7a0u;
        // 0x8c0dc79e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0dcb04u, regs);
        }
    }
L_8c0dc7a0:;
    // 0x8c0dc7a0: mov.l @(20,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc7a2: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc7a4: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dc7a6: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0dc7a8: mov.w 0x8c0dc828,r2
    regs->r[2] = (uint32_t)(256);
    // 0x8c0dc7aa: add r2,r0
    regs->r[0] += regs->r[2];
    // 0x8c0dc7ac: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c0dc7ae: mov.w @r0,r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0]))));
    // 0x8c0dc7b0: mov.w r0,@(14,r15)
    hal_mem_write16(regs->r[15] + 14u, (uint16_t)(regs->r[0]));
    // 0x8c0dc7b2: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc7b4: mov.l @(16,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc7b6: shll2 r1
    regs->r[1] <<= 2;
    // 0x8c0dc7b8: shll r1
    regs->t = regs->r[1] >> 31; regs->r[1] <<= 1;
    // 0x8c0dc7ba: mov.w 0x8c0dc828,r0
    regs->r[0] = (uint32_t)(256);
    // 0x8c0dc7bc: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c0dc7be: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0dc7c0: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0dc7c2: mov.w r0,@(2,r1)
    hal_mem_write16(regs->r[1] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c0dc7c4: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dc7c6: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dc7c8: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c0dc7ca: bt 0x8c0dc7f8
    regs->cycles += 22;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc7f8; }
L_8c0dc7cc:
    // block 0x8c0dc7cc fp mode pr=? sz=?
    // 0x8c0dc7cc: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc7ce: mov.l 0x8c0dc834,r3
    regs->r[3] = 0x00008000u;
    // 0x8c0dc7d0: mov.w 0x8c0dc82a,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c0dc7d2: mov.l @(r0,r1),r1
    regs->r[1] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c0dc7d4: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c0dc7d6: bt 0x8c0dc7f8
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc7f8; }
L_8c0dc7d8:
    // block 0x8c0dc7d8 fp mode pr=? sz=?
    // 0x8c0dc7d8: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc7da: mov #1,r1
    regs->r[1] = (uint32_t)(1);
    // 0x8c0dc7dc: shad r2,r1
    regs->r[1] = uni_shad(regs->r[1], regs->r[2]);
    // 0x8c0dc7de: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dc7e0: or r1,r0
    regs->r[0] |= regs->r[1];
    // 0x8c0dc7e2: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c0dc7e4: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc7e6: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc7e8: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0dc7ea: shll r2
    regs->t = regs->r[2] >> 31; regs->r[2] <<= 1;
    // 0x8c0dc7ec: mov.w 0x8c0dc828,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dc7ee: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c0dc7f0: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0dc7f2: mov.w @(2,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 2u))));
    // 0x8c0dc7f4: or #1,r0
    regs->r[0] |= 1u;
    // 0x8c0dc7f6: mov.w r0,@(2,r2)
    hal_mem_write16(regs->r[2] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 16;
L_8c0dc7f8:
    // block 0x8c0dc7f8 fp mode pr=? sz=?
    // 0x8c0dc7f8: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dc7fa: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dc7fc: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c0dc7fe: bt 0x8c0dc8b0
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc8b0; }
L_8c0dc800:
    // block 0x8c0dc800 fp mode pr=? sz=?
    // 0x8c0dc800: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0dc802: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c0dc804: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc806: mov.w 0x8c0dc82c,r2
    regs->r[2] = (uint32_t)(1536);
    // 0x8c0dc808: mov.w 0x8c0dc82e,r0
    regs->r[0] = (uint32_t)(624);
    // 0x8c0dc80a: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dc80c: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0dc80e: cmp/eq r2,r1
    regs->t = regs->r[1] == regs->r[2];
    // 0x8c0dc810: bf 0x8c0dc816
    regs->cycles += 9;
    if (!regs->t) { regs->cycles += 1; goto L_8c0dc816; }
L_8c0dc812:
    // block 0x8c0dc812 fp mode pr=? sz=?
    // 0x8c0dc812: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c0dc814: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    regs->cycles += 2;
L_8c0dc816:
    // block 0x8c0dc816 fp mode pr=? sz=?
    // 0x8c0dc816: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc818: mov.w 0x8c0dc830,r2
    regs->r[2] = (uint32_t)(12288);
    // 0x8c0dc81a: mov.w 0x8c0dc82e,r0
    regs->r[0] = (uint32_t)(624);
    // 0x8c0dc81c: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dc81e: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0dc820: cmp/eq r2,r1
    regs->t = regs->r[1] == regs->r[2];
    // 0x8c0dc822: bra 0x8c0dc838
    regs->cycles += 8;
    {
        // 0x8c0dc824: nop (delay slot)
        goto L_8c0dc838;
    }
L_8c0dc838:
    // block 0x8c0dc838 fp mode pr=? sz=?
    // 0x8c0dc838: bf 0x8c0dc83e
    regs->cycles += 1;
    if (!regs->t) { regs->cycles += 1; goto L_8c0dc83e; }
L_8c0dc83a:
    // block 0x8c0dc83a fp mode pr=? sz=?
    // 0x8c0dc83a: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c0dc83c: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    regs->cycles += 2;
L_8c0dc83e:
    // block 0x8c0dc83e fp mode pr=? sz=?
    // 0x8c0dc83e: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc840: mov.l 0x8c0dc8d4,r2
    regs->r[2] = 0x00018000u;
    // 0x8c0dc842: mov.w 0x8c0dc8ce,r0
    regs->r[0] = (uint32_t)(624);
    // 0x8c0dc844: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dc846: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0dc848: cmp/eq r2,r1
    regs->t = regs->r[1] == regs->r[2];
    // 0x8c0dc84a: bf 0x8c0dc850
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c0dc850; }
L_8c0dc84c:
    // block 0x8c0dc84c fp mode pr=? sz=?
    // 0x8c0dc84c: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c0dc84e: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    regs->cycles += 2;
L_8c0dc850:
    // block 0x8c0dc850 fp mode pr=? sz=?
    // 0x8c0dc850: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc852: mov.l 0x8c0dc8d8,r2
    regs->r[2] = 0x000c0000u;
    // 0x8c0dc854: mov.w 0x8c0dc8ce,r0
    regs->r[0] = (uint32_t)(624);
    // 0x8c0dc856: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dc858: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0dc85a: cmp/eq r2,r1
    regs->t = regs->r[1] == regs->r[2];
    // 0x8c0dc85c: bf 0x8c0dc862
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c0dc862; }
L_8c0dc85e:
    // block 0x8c0dc85e fp mode pr=? sz=?
    // 0x8c0dc85e: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c0dc860: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    regs->cycles += 2;
L_8c0dc862:
    // block 0x8c0dc862 fp mode pr=? sz=?
    // 0x8c0dc862: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c0dc864: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0dc866: bf 0x8c0dc87c
    regs->cycles += 3;
    if (!regs->t) { regs->cycles += 1; goto L_8c0dc87c; }
L_8c0dc868:
    // block 0x8c0dc868 fp mode pr=? sz=?
    // 0x8c0dc868: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc86a: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc86c: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0dc86e: shll r2
    regs->t = regs->r[2] >> 31; regs->r[2] <<= 1;
    // 0x8c0dc870: mov.w 0x8c0dc8d0,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dc872: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c0dc874: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0dc876: mov.w @(4,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 4u))));
    // 0x8c0dc878: add #-1,r0
    regs->r[0] += (uint32_t)((-1));
    // 0x8c0dc87a: mov.w r0,@(4,r2)
    hal_mem_write16(regs->r[2] + 4u, (uint16_t)(regs->r[0]));
    regs->cycles += 10;
L_8c0dc87c:
    // block 0x8c0dc87c fp mode pr=? sz=?
    // 0x8c0dc87c: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc87e: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc880: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0dc882: shll r2
    regs->t = regs->r[2] >> 31; regs->r[2] <<= 1;
    // 0x8c0dc884: mov.w 0x8c0dc8d0,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dc886: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c0dc888: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0dc88a: mov.w @(4,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 4u))));
    // 0x8c0dc88c: cmp/pz r0
    regs->t = (int32_t)(regs->r[0]) >= 0;
    // 0x8c0dc88e: bt 0x8c0dc8b0
    regs->cycles += 10;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc8b0; }
L_8c0dc890:
    // block 0x8c0dc890 fp mode pr=? sz=?
    // 0x8c0dc890: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc892: mov #1,r2
    regs->r[2] = (uint32_t)(1);
    // 0x8c0dc894: shad r3,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[3]);
    // 0x8c0dc896: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dc898: or r2,r0
    regs->r[0] |= regs->r[2];
    // 0x8c0dc89a: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c0dc89c: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc89e: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc8a0: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dc8a2: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0dc8a4: mov.w 0x8c0dc8d0,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dc8a6: add r1,r2
    regs->r[2] += regs->r[1];
    // 0x8c0dc8a8: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0dc8aa: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c0dc8ac: or #2,r0
    regs->r[0] |= 2u;
    // 0x8c0dc8ae: mov.w r0,@(2,r3)
    hal_mem_write16(regs->r[3] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 16;
L_8c0dc8b0:
    // block 0x8c0dc8b0 fp mode pr=? sz=?
    // 0x8c0dc8b0: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dc8b2: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dc8b4: tst #4,r0
    regs->t = (regs->r[0] & 4u) == 0;
    // 0x8c0dc8b6: bt 0x8c0dc8fc
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc8fc; }
L_8c0dc8b8:
    // block 0x8c0dc8b8 fp mode pr=? sz=?
    // 0x8c0dc8b8: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dc8ba: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dc8bc: tst #8,r0
    regs->t = (regs->r[0] & 8u) == 0;
    // 0x8c0dc8be: bt 0x8c0dc8fc
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc8fc; }
L_8c0dc8c0:
    // block 0x8c0dc8c0 fp mode pr=? sz=?
    // 0x8c0dc8c0: mov.l @(20,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc8c2: mov.w 0x8c0dc8d2,r1
    regs->r[1] = (uint32_t)(1172);
    // 0x8c0dc8c4: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c0dc8c6: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c0dc8c8: bt 0x8c0dc8fc
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc8fc; }
L_8c0dc8ca:
    // block 0x8c0dc8ca fp mode pr=? sz=?
    // 0x8c0dc8ca: bra 0x8c0dc8dc
    regs->cycles += 2;
    {
        // 0x8c0dc8cc: nop (delay slot)
        goto L_8c0dc8dc;
    }
L_8c0dc8dc:
    // block 0x8c0dc8dc fp mode pr=? sz=?
    // 0x8c0dc8dc: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc8de: mov #1,r2
    regs->r[2] = (uint32_t)(1);
    // 0x8c0dc8e0: shad r3,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[3]);
    // 0x8c0dc8e2: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dc8e4: or r2,r0
    regs->r[0] |= regs->r[2];
    // 0x8c0dc8e6: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c0dc8e8: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc8ea: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc8ec: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dc8ee: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0dc8f0: mov.w 0x8c0dc97e,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dc8f2: add r1,r2
    regs->r[2] += regs->r[1];
    // 0x8c0dc8f4: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0dc8f6: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c0dc8f8: or #4,r0
    regs->r[0] |= 4u;
    // 0x8c0dc8fa: mov.w r0,@(2,r3)
    hal_mem_write16(regs->r[3] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 16;
L_8c0dc8fc:
    // block 0x8c0dc8fc fp mode pr=? sz=?
    // 0x8c0dc8fc: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dc8fe: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dc900: tst #16,r0
    regs->t = (regs->r[0] & 16u) == 0;
    // 0x8c0dc902: bt 0x8c0dc942
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc942; }
L_8c0dc904:
    // block 0x8c0dc904 fp mode pr=? sz=?
    // 0x8c0dc904: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dc906: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dc908: tst #32,r0
    regs->t = (regs->r[0] & 32u) == 0;
    // 0x8c0dc90a: bt 0x8c0dc942
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc942; }
L_8c0dc90c:
    // block 0x8c0dc90c fp mode pr=? sz=?
    // 0x8c0dc90c: mov.l @(20,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc90e: mov.w 0x8c0dc980,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0dc910: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c0dc912: mov.l 0x8c0dc988,r3
    regs->r[3] = 0x8c0a3836u;
    // 0x8c0dc914: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c0dc918u;
        // 0x8c0dc916: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3836u, regs);
        }
    }
L_8c0dc918:;
    // 0x8c0dc918: mov.l r0,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[0]);
    // 0x8c0dc91a: mov.w 0x8c0dc982,r2
    regs->r[2] = (uint32_t)(1172);
    // 0x8c0dc91c: mov.l @(r0,r2),r0
    regs->r[0] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c0dc91e: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c0dc920: bt 0x8c0dc942
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc942; }
L_8c0dc922:
    // block 0x8c0dc922 fp mode pr=? sz=?
    // 0x8c0dc922: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc924: mov #1,r1
    regs->r[1] = (uint32_t)(1);
    // 0x8c0dc926: shad r3,r1
    regs->r[1] = uni_shad(regs->r[1], regs->r[3]);
    // 0x8c0dc928: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dc92a: or r1,r2
    regs->r[2] |= regs->r[1];
    // 0x8c0dc92c: mov.l r2,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[2]);
    // 0x8c0dc92e: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc930: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc932: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dc934: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0dc936: mov.w 0x8c0dc97e,r2
    regs->r[2] = (uint32_t)(256);
    // 0x8c0dc938: add r1,r2
    regs->r[2] += regs->r[1];
    // 0x8c0dc93a: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0dc93c: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c0dc93e: or #16,r0
    regs->r[0] |= 16u;
    // 0x8c0dc940: mov.w r0,@(2,r3)
    hal_mem_write16(regs->r[3] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 16;
L_8c0dc942:
    // block 0x8c0dc942 fp mode pr=? sz=?
    // 0x8c0dc942: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dc944: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dc946: mov.w 0x8c0dc984,r3
    regs->r[3] = (uint32_t)(512);
    // 0x8c0dc948: tst r3,r0
    regs->t = (regs->r[0] & regs->r[3]) == 0;
    // 0x8c0dc94a: bt 0x8c0dc97a
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc97a; }
L_8c0dc94c:
    // block 0x8c0dc94c fp mode pr=? sz=?
    // 0x8c0dc94c: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc94e: mov.l 0x8c0dc98c,r2
    regs->r[2] = 0x00020000u;
    // 0x8c0dc950: mov.w 0x8c0dc986,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c0dc952: mov.l @(r0,r1),r1
    regs->r[1] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c0dc954: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c0dc956: bt 0x8c0dc97a
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc97a; }
L_8c0dc958:
    // block 0x8c0dc958 fp mode pr=? sz=?
    // 0x8c0dc958: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc95a: mov #1,r1
    regs->r[1] = (uint32_t)(1);
    // 0x8c0dc95c: shad r3,r1
    regs->r[1] = uni_shad(regs->r[1], regs->r[3]);
    // 0x8c0dc95e: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dc960: or r1,r0
    regs->r[0] |= regs->r[1];
    // 0x8c0dc962: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c0dc964: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc966: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc968: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dc96a: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0dc96c: mov.w 0x8c0dc97e,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dc96e: add r1,r2
    regs->r[2] += regs->r[1];
    // 0x8c0dc970: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0dc972: mov.w 0x8c0dc984,r2
    regs->r[2] = (uint32_t)(512);
    // 0x8c0dc974: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c0dc976: or r2,r0
    regs->r[0] |= regs->r[2];
    // 0x8c0dc978: mov.w r0,@(2,r3)
    hal_mem_write16(regs->r[3] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 17;
L_8c0dc97a:
    // block 0x8c0dc97a fp mode pr=? sz=?
    // 0x8c0dc97a: bra 0x8c0dc990
    regs->cycles += 2;
    {
        // 0x8c0dc97c: nop (delay slot)
        goto L_8c0dc990;
    }
L_8c0dc990:
    // block 0x8c0dc990 fp mode pr=? sz=?
    // 0x8c0dc990: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dc992: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dc994: tst #64,r0
    regs->t = (regs->r[0] & 64u) == 0;
    // 0x8c0dc996: bt 0x8c0dc9c4
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc9c4; }
L_8c0dc998:
    // block 0x8c0dc998 fp mode pr=? sz=?
    // 0x8c0dc998: mov.l @(20,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc99a: mov.w 0x8c0dca2a,r1
    regs->r[1] = (uint32_t)(1264);
    // 0x8c0dc99c: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c0dc99e: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0dc9a0: tst #128,r0
    regs->t = (regs->r[0] & 128u) == 0;
    // 0x8c0dc9a2: bt 0x8c0dc9c4
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0dc9c4; }
L_8c0dc9a4:
    // block 0x8c0dc9a4 fp mode pr=? sz=?
    // 0x8c0dc9a4: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc9a6: mov #1,r2
    regs->r[2] = (uint32_t)(1);
    // 0x8c0dc9a8: shad r3,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[3]);
    // 0x8c0dc9aa: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dc9ac: or r2,r0
    regs->r[0] |= regs->r[2];
    // 0x8c0dc9ae: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c0dc9b0: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc9b2: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc9b4: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dc9b6: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0dc9b8: mov.w 0x8c0dca2c,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dc9ba: add r1,r2
    regs->r[2] += regs->r[1];
    // 0x8c0dc9bc: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0dc9be: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c0dc9c0: or #64,r0
    regs->r[0] |= 64u;
    // 0x8c0dc9c2: mov.w r0,@(2,r3)
    hal_mem_write16(regs->r[3] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 16;
L_8c0dc9c4:
    // block 0x8c0dc9c4 fp mode pr=? sz=?
    // 0x8c0dc9c4: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dc9c6: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dc9c8: tst #128,r0
    regs->t = (regs->r[0] & 128u) == 0;
    // 0x8c0dc9ca: bt 0x8c0dca04
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0dca04; }
L_8c0dc9cc:
    // block 0x8c0dc9cc fp mode pr=? sz=?
    // 0x8c0dc9cc: mov.l @(20,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc9ce: mov.w 0x8c0dca2e,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0dc9d0: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c0dc9d2: mov.l 0x8c0dca34,r3
    regs->r[3] = 0x8c0a3836u;
    // 0x8c0dc9d4: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c0dc9d8u;
        // 0x8c0dc9d6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3836u, regs);
        }
    }
L_8c0dc9d8:;
    // 0x8c0dc9d8: mov.l r0,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[0]);
    // 0x8c0dc9da: mov.w 0x8c0dca2a,r2
    regs->r[2] = (uint32_t)(1264);
    // 0x8c0dc9dc: mov.b @(r0,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c0dc9de: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0dc9e0: tst #128,r0
    regs->t = (regs->r[0] & 128u) == 0;
    // 0x8c0dc9e2: bt 0x8c0dca04
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0dca04; }
L_8c0dc9e4:
    // block 0x8c0dc9e4 fp mode pr=? sz=?
    // 0x8c0dc9e4: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc9e6: mov #1,r2
    regs->r[2] = (uint32_t)(1);
    // 0x8c0dc9e8: shad r3,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[3]);
    // 0x8c0dc9ea: mov.l @(8,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dc9ec: or r2,r1
    regs->r[1] |= regs->r[2];
    // 0x8c0dc9ee: mov.l r1,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[1]);
    // 0x8c0dc9f0: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dc9f2: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dc9f4: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dc9f6: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0dc9f8: mov.w 0x8c0dca2c,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dc9fa: add r1,r2
    regs->r[2] += regs->r[1];
    // 0x8c0dc9fc: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0dc9fe: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c0dca00: or #128,r0
    regs->r[0] |= 128u;
    // 0x8c0dca02: mov.w r0,@(2,r3)
    hal_mem_write16(regs->r[3] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 16;
L_8c0dca04:
    // block 0x8c0dca04 fp mode pr=? sz=?
    // 0x8c0dca04: mov.w @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 14u))));
    // 0x8c0dca06: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0dca08: mov.w 0x8c0dca30,r3
    regs->r[3] = (uint32_t)(1024);
    // 0x8c0dca0a: tst r3,r0
    regs->t = (regs->r[0] & regs->r[3]) == 0;
    // 0x8c0dca0c: bt 0x8c0dca54
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0dca54; }
L_8c0dca0e:
    // block 0x8c0dca0e fp mode pr=? sz=?
    // 0x8c0dca0e: mov.l 0x8c0dca38,r2
    regs->r[2] = 0x00010100u;
    // 0x8c0dca10: mov.l 0x8c0dca3c,r0
    regs->r[0] = 0x8c35bf24u;
    // 0x8c0dca12: mov.l @r0,r1
    regs->r[1] = hal_mem_read32(regs->r[0]);
    // 0x8c0dca14: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c0dca16: bt 0x8c0dca54
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0dca54; }
L_8c0dca18:
    // block 0x8c0dca18 fp mode pr=? sz=?
    // 0x8c0dca18: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dca1a: mov #1,r1
    regs->r[1] = (uint32_t)(1);
    // 0x8c0dca1c: shad r3,r1
    regs->r[1] = uni_shad(regs->r[1], regs->r[3]);
    // 0x8c0dca1e: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dca20: or r1,r0
    regs->r[0] |= regs->r[1];
    // 0x8c0dca22: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c0dca24: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dca26: bra 0x8c0dca40
    regs->cycles += 9;
    {
        // 0x8c0dca28: nop (delay slot)
        goto L_8c0dca40;
    }
L_8c0dca40:
    // block 0x8c0dca40 fp mode pr=? sz=?
    // 0x8c0dca40: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dca42: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dca44: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0dca46: mov.w 0x8c0dca9e,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dca48: add r1,r2
    regs->r[2] += regs->r[1];
    // 0x8c0dca4a: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0dca4c: mov.w 0x8c0dcaa0,r2
    regs->r[2] = (uint32_t)(1024);
    // 0x8c0dca4e: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c0dca50: or r2,r0
    regs->r[0] |= regs->r[2];
    // 0x8c0dca52: mov.w r0,@(2,r3)
    hal_mem_write16(regs->r[3] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 10;
L_8c0dca54:
    // block 0x8c0dca54 fp mode pr=? sz=?
    // 0x8c0dca54: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dca56: mov #1,r1
    regs->r[1] = (uint32_t)(1);
    // 0x8c0dca58: shad r3,r1
    regs->r[1] = uni_shad(regs->r[1], regs->r[3]);
    // 0x8c0dca5a: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dca5c: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c0dca5e: bf 0x8c0dca6e
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c0dca6e; }
L_8c0dca60:
    // block 0x8c0dca60 fp mode pr=? sz=?
    // 0x8c0dca60: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dca62: mov.l 0x8c0dcaa4,r0
    regs->r[0] = 0x8c131b28u;
    // 0x8c0dca64: mov.l @(r0,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dca66: mov.l @(16,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dca68: mov.l @(20,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dca6a: jsr @r3
    regs->cycles += 7;
    {
        const uint32_t target = regs->r[3];
        regs->pr = 0x8c0dca6eu;
        // 0x8c0dca6c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, target, regs);
        }
    }
L_8c0dca6e:
    // block 0x8c0dca6e fp mode pr=? sz=?
    // 0x8c0dca6e: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dca70: add #1,r3
    regs->r[3] += (uint32_t)(1);
    // 0x8c0dca72: mov.l r3,@(16,r15)
    hal_mem_write32(regs->r[15] + 16u, regs->r[3]);
    regs->cycles += 3;
L_8c0dca74:
    // block 0x8c0dca74 fp mode pr=? sz=?
    // 0x8c0dca74: mov #32,r2
    regs->r[2] = (uint32_t)(32);
    // 0x8c0dca76: mov.l @(16,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0dca78: cmp/ge r2,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[2]);
    // 0x8c0dca7a: bt 0x8c0dca80
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0dca80; }
L_8c0dca7c:
    // block 0x8c0dca7c fp mode pr=? sz=?
    // 0x8c0dca7c: bra 0x8c0dc784
    regs->cycles += 2;
    {
        // 0x8c0dca7e: nop (delay slot)
        if (calls->poll) calls->poll(calls->context, 0x8c0dc784u, regs); goto L_8c0dc784;
    }
L_8c0dca80:
    // block 0x8c0dca80 fp mode pr=? sz=?
    // 0x8c0dca80: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dca82: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0dca84: bt 0x8c0dca8e
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c0dca8e; }
L_8c0dca86:
    // block 0x8c0dca86 fp mode pr=? sz=?
    // 0x8c0dca86: mov.l @(8,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dca88: mov.l @(20,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c0dca8a: bsr 0x8c0dcaa8
    regs->cycles += 4;
    {
        regs->pr = 0x8c0dca8eu;
        // 0x8c0dca8c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0dcaa8u, regs);
        }
    }
L_8c0dca8e:
    // block 0x8c0dca8e fp mode pr=? sz=?
    // 0x8c0dca8e: add #24,r15
    regs->r[15] += (uint32_t)(24);
    // 0x8c0dca90: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C076EAC: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c076eac(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c076eac:
    // block 0x8c076eac fp mode pr=? sz=?
    // 0x8c076eac: add #-4,r15
    regs->r[15] += (uint32_t)((-4));
    // 0x8c076eae: mov.l r4,@r15
    hal_mem_write32(regs->r[15], regs->r[4]);
    // 0x8c076eb0: mov.l @r15,r1
    regs->r[1] = hal_mem_read32(regs->r[15]);
    // 0x8c076eb2: mov.w 0x8c076edc,r0
    regs->r[0] = (uint32_t)(1278);
    // 0x8c076eb4: mov.w @(r0,r1),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1] + regs->r[0]))));
    // 0x8c076eb6: cmp/pl r3
    regs->t = (int32_t)(regs->r[3]) > 0;
    // 0x8c076eb8: bf 0x8c076ec4
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c076ec4; }
L_8c076eba:
    // block 0x8c076eba fp mode pr=? sz=?
    // 0x8c076eba: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c076ebc: mov.w 0x8c076edc,r0
    regs->r[0] = (uint32_t)(1278);
    // 0x8c076ebe: mov.w @(r0,r2),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + regs->r[0]))));
    // 0x8c076ec0: add #-1,r3
    regs->r[3] += (uint32_t)((-1));
    // 0x8c076ec2: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    regs->cycles += 5;
L_8c076ec4:
    // block 0x8c076ec4 fp mode pr=? sz=?
    // 0x8c076ec4: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c076ec6: mov.w 0x8c076edc,r0
    regs->r[0] = (uint32_t)(1278);
    // 0x8c076ec8: mov.w @(r0,r2),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + regs->r[0]))));
    // 0x8c076eca: cmp/pl r3
    regs->t = (int32_t)(regs->r[3]) > 0;
    // 0x8c076ecc: bt 0x8c076ed6
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c076ed6; }
L_8c076ece:
    // block 0x8c076ece fp mode pr=? sz=?
    // 0x8c076ece: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c076ed0: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c076ed2: mov.w 0x8c076edc,r0
    regs->r[0] = (uint32_t)(1278);
    // 0x8c076ed4: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    regs->cycles += 4;
L_8c076ed6:
    // block 0x8c076ed6 fp mode pr=? sz=?
    // 0x8c076ed6: add #4,r15
    regs->r[15] += (uint32_t)(4);
    regs->cycles += 3u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C076EDE: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c076ede(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c076ede:
    // block 0x8c076ede fp mode pr=? sz=?
    // 0x8c076ede: add #-4,r15
    regs->r[15] += (uint32_t)((-4));
    // 0x8c076ee0: mov.l r4,@r15
    hal_mem_write32(regs->r[15], regs->r[4]);
    // 0x8c076ee2: mov.l @r15,r1
    regs->r[1] = hal_mem_read32(regs->r[15]);
    // 0x8c076ee4: mov.w 0x8c076f0e,r0
    regs->r[0] = (uint32_t)(1280);
    // 0x8c076ee6: mov.w @(r0,r1),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1] + regs->r[0]))));
    // 0x8c076ee8: cmp/pl r3
    regs->t = (int32_t)(regs->r[3]) > 0;
    // 0x8c076eea: bf 0x8c076ef6
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c076ef6; }
L_8c076eec:
    // block 0x8c076eec fp mode pr=? sz=?
    // 0x8c076eec: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c076eee: mov.w 0x8c076f0e,r0
    regs->r[0] = (uint32_t)(1280);
    // 0x8c076ef0: mov.w @(r0,r2),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + regs->r[0]))));
    // 0x8c076ef2: add #-1,r3
    regs->r[3] += (uint32_t)((-1));
    // 0x8c076ef4: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    regs->cycles += 5;
L_8c076ef6:
    // block 0x8c076ef6 fp mode pr=? sz=?
    // 0x8c076ef6: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c076ef8: mov.w 0x8c076f0e,r0
    regs->r[0] = (uint32_t)(1280);
    // 0x8c076efa: mov.w @(r0,r2),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + regs->r[0]))));
    // 0x8c076efc: cmp/pl r3
    regs->t = (int32_t)(regs->r[3]) > 0;
    // 0x8c076efe: bt 0x8c076f08
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c076f08; }
L_8c076f00:
    // block 0x8c076f00 fp mode pr=? sz=?
    // 0x8c076f00: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c076f02: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c076f04: mov.w 0x8c076f0e,r0
    regs->r[0] = (uint32_t)(1280);
    // 0x8c076f06: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    regs->cycles += 4;
L_8c076f08:
    // block 0x8c076f08 fp mode pr=? sz=?
    // 0x8c076f08: add #4,r15
    regs->r[15] += (uint32_t)(4);
    regs->cycles += 3u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0773F8: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0773f8(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0773f8:
    // block 0x8c0773f8 fp mode pr=? sz=?
    // 0x8c0773f8: add #-28,r15
    regs->r[15] += (uint32_t)((-28));
    // 0x8c0773fa: mov.l r4,@(24,r15)
    hal_mem_write32(regs->r[15] + 24u, regs->r[4]);
    // 0x8c0773fc: mov.l @(24,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 24u);
    // 0x8c0773fe: mov.w 0x8c07745e,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c077400: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c077402: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c077404: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c077406: mov.l r0,@(16,r15)
    hal_mem_write32(regs->r[15] + 16u, regs->r[0]);
    // 0x8c077408: mov.l @(24,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 24u);
    // 0x8c07740a: mov.w 0x8c07745e,r2
    regs->r[2] = (uint32_t)(220);
    // 0x8c07740c: mov.l @(r0,r2),r0
    regs->r[0] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c07740e: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c077410: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c077412: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c077414: mov.l r0,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[0]);
    // 0x8c077416: mov.w 0x8c077460,r3
    regs->r[3] = (uint32_t)(504);
    // 0x8c077418: mov.l @(16,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07741a: mul.l r3,r1
    regs->macl = regs->r[1] * regs->r[3];
    // 0x8c07741c: sts macl,r3
    regs->r[3] = regs->macl;
    // 0x8c07741e: mov.l 0x8c077468,r2
    regs->r[2] = 0x8c27cba4u;
    // 0x8c077420: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c077422: mov.l r3,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[3]);
    // 0x8c077424: mov.l @(12,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c077426: shll2 r1
    regs->r[1] <<= 2;
    // 0x8c077428: shll2 r1
    regs->r[1] <<= 2;
    // 0x8c07742a: shll r1
    regs->t = regs->r[1] >> 31; regs->r[1] <<= 1;
    // 0x8c07742c: mov.w 0x8c077462,r0
    regs->r[0] = (uint32_t)(252);
    // 0x8c07742e: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c077430: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c077432: mov.l r1,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[1]);
    // 0x8c077434: mov.l @(24,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 24u);
    // 0x8c077436: mov.w 0x8c077464,r1
    regs->r[1] = (uint32_t)(1190);
    // 0x8c077438: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c07743a: mov.l r1,@r15
    hal_mem_write32(regs->r[15], regs->r[1]);
    // 0x8c07743c: mov.l @(24,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 24u);
    // 0x8c07743e: mov.w 0x8c077466,r1
    regs->r[1] = (uint32_t)(1264);
    // 0x8c077440: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c077442: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c077444: tst #128,r0
    regs->t = (regs->r[0] & 128u) == 0;
    // 0x8c077446: bt 0x8c07744e
    regs->cycles += 40;
    if (regs->t) { regs->cycles += 1; goto L_8c07744e; }
L_8c077448:
    // block 0x8c077448 fp mode pr=? sz=?
    // 0x8c077448: add #28,r15
    regs->r[15] += (uint32_t)(28);
    regs->cycles += 3u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07744e:
    // block 0x8c07744e fp mode pr=? sz=?
    // 0x8c07744e: mov.l 0x8c07746c,r3
    regs->r[3] = 0x00010100u;
    // 0x8c077450: mov.l 0x8c077470,r1
    regs->r[1] = 0x8c35bf24u;
    // 0x8c077452: mov.l @r1,r2
    regs->r[2] = hal_mem_read32(regs->r[1]);
    // 0x8c077454: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c077456: bt 0x8c077474
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c077474; }
L_8c077458:
    // block 0x8c077458 fp mode pr=? sz=?
    // 0x8c077458: add #28,r15
    regs->r[15] += (uint32_t)(28);
    regs->cycles += 3u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c077474:
    // block 0x8c077474 fp mode pr=? sz=?
    // 0x8c077474: mov.l @(24,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 24u);
    // 0x8c077476: mov.w 0x8c0774c0,r2
    regs->r[2] = (uint32_t)(512);
    // 0x8c077478: mov.w 0x8c0774c2,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c07747a: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07747c: or r2,r1
    regs->r[1] |= regs->r[2];
    // 0x8c07747e: mov.w 0x8c0774c2,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c077480: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c077482: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c077484: mov.w @(20,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 20u))));
    // 0x8c077486: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c077488: bt 0x8c077492
    regs->cycles += 11;
    if (regs->t) { regs->cycles += 1; goto L_8c077492; }
L_8c07748a:
    // block 0x8c07748a fp mode pr=? sz=?
    // 0x8c07748a: mov.l @r15,r1
    regs->r[1] = hal_mem_read32(regs->r[15]);
    // 0x8c07748c: mov.w @(20,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1] + 20u))));
    // 0x8c07748e: add #-1,r0
    regs->r[0] += (uint32_t)((-1));
    // 0x8c077490: mov.w r0,@(20,r1)
    hal_mem_write16(regs->r[1] + 20u, (uint16_t)(regs->r[0]));
    regs->cycles += 4;
L_8c077492:
    // block 0x8c077492 fp mode pr=? sz=?
    // 0x8c077492: mov.l @(24,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 24u);
    // 0x8c077494: mov.w 0x8c0774c4,r1
    regs->r[1] = (uint32_t)(1264);
    // 0x8c077496: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c077498: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07749a: tst #192,r0
    regs->t = (regs->r[0] & 192u) == 0;
    // 0x8c07749c: bt 0x8c0774a4
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0774a4; }
L_8c07749e:
    // block 0x8c07749e fp mode pr=? sz=?
    // 0x8c07749e: add #28,r15
    regs->r[15] += (uint32_t)(28);
    regs->cycles += 3u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0774a4:
    // block 0x8c0774a4 fp mode pr=? sz=?
    // 0x8c0774a4: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c0774a6: mov.w @(20,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 20u))));
    // 0x8c0774a8: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0774aa: bf 0x8c0774ba
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; goto L_8c0774ba; }
L_8c0774ac:
    // block 0x8c0774ac fp mode pr=? sz=?
    // 0x8c0774ac: mov.l @(24,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 24u);
    // 0x8c0774ae: mov.w 0x8c0774c6,r2
    regs->r[2] = (uint32_t)((-513));
    // 0x8c0774b0: mov.w 0x8c0774c2,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c0774b2: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0774b4: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0774b6: mov.w 0x8c0774c2,r0
    regs->r[0] = (uint32_t)(1180);
    // 0x8c0774b8: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 7;
L_8c0774ba:
    // block 0x8c0774ba fp mode pr=? sz=?
    // 0x8c0774ba: add #28,r15
    regs->r[15] += (uint32_t)(28);
    regs->cycles += 3u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C07CBD8: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c07cbd8(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c07cbd8:
    // block 0x8c07cbd8 fp mode pr=? sz=?
    // 0x8c07cbd8: add #-4,r15
    regs->r[15] += (uint32_t)((-4));
    // 0x8c07cbda: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07cbdc: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c07cbde: bra 0x8c07cbf4
    regs->cycles += 5;
    {
        // 0x8c07cbe0: nop (delay slot)
        goto L_8c07cbf4;
    }
L_8c07cbe2:
    // block 0x8c07cbe2 fp mode pr=? sz=?
    // 0x8c07cbe2: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c07cbe4: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c07cbe6: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07cbe8: mov.l 0x8c07cc04,r2
    regs->r[2] = 0x8c217500u;
    // 0x8c07cbea: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c07cbec: mov.l r3,@r2
    hal_mem_write32(regs->r[2], regs->r[3]);
    // 0x8c07cbee: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c07cbf0: add #1,r0
    regs->r[0] += (uint32_t)(1);
    // 0x8c07cbf2: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 9;
L_8c07cbf4:
    // block 0x8c07cbf4 fp mode pr=? sz=?
    // 0x8c07cbf4: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c07cbf6: mov #16,r3
    regs->r[3] = (uint32_t)(16);
    // 0x8c07cbf8: cmp/ge r3,r0
    regs->t = (int32_t)(regs->r[0]) >= (int32_t)(regs->r[3]);
    // 0x8c07cbfa: bf 0x8c07cbe2
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c07cbe2u, regs); goto L_8c07cbe2; }
L_8c07cbfc:
    // block 0x8c07cbfc fp mode pr=? sz=?
    // 0x8c07cbfc: add #4,r15
    regs->r[15] += (uint32_t)(4);
    regs->cycles += 3u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C09EB60: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c09eb60(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c09eb60:
    // block 0x8c09eb60 fp mode pr=? sz=?
    // 0x8c09eb60: add #-4,r15
    regs->r[15] += (uint32_t)((-4));
    // 0x8c09eb62: mov.l r4,@r15
    hal_mem_write32(regs->r[15], regs->r[4]);
    // 0x8c09eb64: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c09eb66: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c09eb68: mov.w @(2,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 2u))));
    // 0x8c09eb6a: mov.w @r3,r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3]))));
    // 0x8c09eb6c: or r0,r1
    regs->r[1] |= regs->r[0];
    // 0x8c09eb6e: mov.w r1,@r3
    hal_mem_write16(regs->r[3], (uint16_t)(regs->r[1]));
    // 0x8c09eb70: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c09eb72: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c09eb74: mov.w r0,@(2,r3)
    hal_mem_write16(regs->r[3] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c09eb76: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c09eb78: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c09eb7a: mov.w @(4,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 4u))));
    // 0x8c09eb7c: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c09eb7e: mov.w @r3,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3]))));
    // 0x8c09eb80: and r0,r2
    regs->r[2] &= regs->r[0];
    // 0x8c09eb82: mov.w r2,@r3
    hal_mem_write16(regs->r[3], (uint16_t)(regs->r[2]));
    // 0x8c09eb84: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c09eb86: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c09eb88: mov.w r0,@(4,r3)
    hal_mem_write16(regs->r[3] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c09eb8a: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c09eb8c: add #4,r15
    regs->r[15] += (uint32_t)(4);
    regs->cycles += 25u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0A4A78: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0a4a78(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0a4a78:
    // block 0x8c0a4a78 fp mode pr=? sz=?
    // 0x8c0a4a78: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c0a4a7a: add #-16,r15
    regs->r[15] += (uint32_t)((-16));
    // 0x8c0a4a7c: mov.l r4,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[4]);
    // 0x8c0a4a7e: mov.l @(12,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c0a4a80: mov.w 0x8c0a4ada,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0a4a82: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c0a4a84: mov.l 0x8c0a4ae0,r3
    regs->r[3] = 0x8c0a3836u;
    // 0x8c0a4a86: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c0a4a8au;
        // 0x8c0a4a88: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3836u, regs);
        }
    }
L_8c0a4a8a:;
    // 0x8c0a4a8a: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c0a4a8c: mov.l @(12,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c0a4a8e: mov.l r3,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[3]);
    // 0x8c0a4a90: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0a4a92: mov.l r2,@r15
    hal_mem_write32(regs->r[15], regs->r[2]);
    // 0x8c0a4a94: mov.l @(12,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c0a4a96: mov #-2,r2
    regs->r[2] = (uint32_t)((-2));
    // 0x8c0a4a98: mov.w 0x8c0a4adc,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0a4a9a: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0a4a9c: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0a4a9e: mov.w 0x8c0a4adc,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0a4aa0: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c0a4aa2: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0a4aa4: mov.w @r3,r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3]))));
    // 0x8c0a4aa6: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0a4aa8: mov.w @r3,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3]))));
    // 0x8c0a4aaa: cmp/eq r3,r1
    regs->t = regs->r[1] == regs->r[3];
    // 0x8c0a4aac: bf 0x8c0a4ab6
    regs->cycles += 18;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a4ab6; }
L_8c0a4aae:
    // block 0x8c0a4aae fp mode pr=? sz=?
    // 0x8c0a4aae: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0a4ab0: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0a4ab6:
    // block 0x8c0a4ab6 fp mode pr=? sz=?
    // 0x8c0a4ab6: mov.l @(12,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c0a4ab8: mov.w 0x8c0a4ade,r1
    regs->r[1] = (uint32_t)(140);
    // 0x8c0a4aba: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c0a4abc: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a4abe: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c0a4ac0: bt 0x8c0a4ae4
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0a4ae4; }
L_8c0a4ac2:
    // block 0x8c0a4ac2 fp mode pr=? sz=?
    // 0x8c0a4ac2: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0a4ac4: mov.w @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2]))));
    // 0x8c0a4ac6: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c0a4ac8: mov.w @r2,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2]))));
    // 0x8c0a4aca: cmp/ge r2,r3
    regs->t = (int32_t)(regs->r[3]) >= (int32_t)(regs->r[2]);
    // 0x8c0a4acc: bt 0x8c0a4ad6
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0a4ad6; }
L_8c0a4ace:
    // block 0x8c0a4ace fp mode pr=? sz=?
    // 0x8c0a4ace: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0a4ad0: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0a4ad6:
    // block 0x8c0a4ad6 fp mode pr=? sz=?
    // 0x8c0a4ad6: bra 0x8c0a4af8
    regs->cycles += 2;
    {
        // 0x8c0a4ad8: nop (delay slot)
        goto L_8c0a4af8;
    }
L_8c0a4ae4:
    // block 0x8c0a4ae4 fp mode pr=? sz=?
    // 0x8c0a4ae4: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0a4ae6: mov.w @r3,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3]))));
    // 0x8c0a4ae8: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0a4aea: mov.w @r3,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3]))));
    // 0x8c0a4aec: cmp/gt r3,r2
    regs->t = (int32_t)(regs->r[2]) > (int32_t)(regs->r[3]);
    // 0x8c0a4aee: bf 0x8c0a4af8
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a4af8; }
L_8c0a4af0:
    // block 0x8c0a4af0 fp mode pr=? sz=?
    // 0x8c0a4af0: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0a4af2: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0a4af8:
    // block 0x8c0a4af8 fp mode pr=? sz=?
    // 0x8c0a4af8: mov.l @(12,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c0a4afa: mov.w 0x8c0a4b34,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0a4afc: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0a4afe: or #1,r0
    regs->r[0] |= 1u;
    // 0x8c0a4b00: mov.w 0x8c0a4b34,r1
    regs->r[1] = (uint32_t)(1176);
    // 0x8c0a4b02: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0a4b04: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c0a4b06: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0a4b08: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 11u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0CF610: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0cf610(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0cf610:
    // block 0x8c0cf610 fp mode pr=? sz=?
    // 0x8c0cf610: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c0cf612: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c0cf614: mov.l r5,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[5]);
    // 0x8c0cf616: mov.l r6,@r15
    hal_mem_write32(regs->r[15], regs->r[6]);
    // 0x8c0cf618: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0cf61a: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0cf61c: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0cf61e: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c0cf620: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c0cf622: add #12,r15
    regs->r[15] += (uint32_t)(12);
    regs->cycles += 12u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0DCAA8: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0dcaa8(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0dcaa8:
    // block 0x8c0dcaa8 fp mode pr=? sz=?
    // 0x8c0dcaa8: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c0dcaaa: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c0dcaac: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c0dcaae: mov.l r5,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[5]);
    // 0x8c0dcab0: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dcab2: mov.w 0x8c0dcafe,r0
    regs->r[0] = (uint32_t)(248);
    // 0x8c0dcab4: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0dcab6: not r2,r2
    regs->r[2] = ~regs->r[2];
    // 0x8c0dcab8: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dcaba: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0dcabc: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c0dcabe: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0dcac0: mov.l r3,@r15
    hal_mem_write32(regs->r[15], regs->r[3]);
    // 0x8c0dcac2: bra 0x8c0dcae6
    regs->cycles += 15;
    {
        // 0x8c0dcac4: nop (delay slot)
        goto L_8c0dcae6;
    }
L_8c0dcac6:
    // block 0x8c0dcac6 fp mode pr=? sz=?
    // 0x8c0dcac6: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0dcac8: mov #1,r2
    regs->r[2] = (uint32_t)(1);
    // 0x8c0dcaca: shad r3,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[3]);
    // 0x8c0dcacc: mov.l @(4,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0dcace: tst r1,r2
    regs->t = (regs->r[2] & regs->r[1]) == 0;
    // 0x8c0dcad0: bt 0x8c0dcae0
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0dcae0; }
L_8c0dcad2:
    // block 0x8c0dcad2 fp mode pr=? sz=?
    // 0x8c0dcad2: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0dcad4: mov.l 0x8c0dcb00,r0
    regs->r[0] = 0x8c131ba8u;
    // 0x8c0dcad6: mov.l @(r0,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0dcad8: mov.l @r15,r5
    regs->r[5] = hal_mem_read32(regs->r[15]);
    // 0x8c0dcada: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dcadc: jsr @r3
    regs->cycles += 7;
    {
        const uint32_t target = regs->r[3];
        regs->pr = 0x8c0dcae0u;
        // 0x8c0dcade: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, target, regs);
        }
    }
L_8c0dcae0:
    // block 0x8c0dcae0 fp mode pr=? sz=?
    // 0x8c0dcae0: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c0dcae2: add #1,r3
    regs->r[3] += (uint32_t)(1);
    // 0x8c0dcae4: mov.l r3,@r15
    hal_mem_write32(regs->r[15], regs->r[3]);
    regs->cycles += 3;
L_8c0dcae6:
    // block 0x8c0dcae6 fp mode pr=? sz=?
    // 0x8c0dcae6: mov #32,r2
    regs->r[2] = (uint32_t)(32);
    // 0x8c0dcae8: mov.l @r15,r1
    regs->r[1] = hal_mem_read32(regs->r[15]);
    // 0x8c0dcaea: cmp/ge r2,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[2]);
    // 0x8c0dcaec: bf 0x8c0dcac6
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1;  goto L_8c0dcac6; }
L_8c0dcaee:
    // block 0x8c0dcaee fp mode pr=? sz=?
    // 0x8c0dcaee: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c0dcaf0: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0DCB04: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0dcb04(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0dcb04:
    // block 0x8c0dcb04 fp mode pr=? sz=?
    // 0x8c0dcb04: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c0dcb06: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c0dcb08: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c0dcb0a: mov.l r5,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[5]);
    // 0x8c0dcb0c: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dcb0e: mov.w 0x8c0dcb64,r1
    regs->r[1] = (uint32_t)(1172);
    // 0x8c0dcb10: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c0dcb12: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c0dcb14: bf 0x8c0dcb2a
    regs->cycles += 9;
    if (!regs->t) { regs->cycles += 1; goto L_8c0dcb2a; }
L_8c0dcb16:
    // block 0x8c0dcb16 fp mode pr=? sz=?
    // 0x8c0dcb16: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dcb18: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0dcb1a: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0dcb1c: shll r2
    regs->t = regs->r[2] >> 31; regs->r[2] <<= 1;
    // 0x8c0dcb1e: mov.w 0x8c0dcb66,r0
    regs->r[0] = (uint32_t)(256);
    // 0x8c0dcb20: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c0dcb22: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0dcb24: mov.w @r2,r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2]))));
    // 0x8c0dcb26: or #8,r0
    regs->r[0] |= 8u;
    // 0x8c0dcb28: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    regs->cycles += 10;
L_8c0dcb2a:
    // block 0x8c0dcb2a fp mode pr=? sz=?
    // 0x8c0dcb2a: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dcb2c: mov.w 0x8c0dcb68,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0dcb2e: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c0dcb30: mov.l 0x8c0dcb6c,r3
    regs->r[3] = 0x8c0a3836u;
    // 0x8c0dcb32: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c0dcb36u;
        // 0x8c0dcb34: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3836u, regs);
        }
    }
L_8c0dcb36:;
    // 0x8c0dcb36: mov.l r0,@r15
    hal_mem_write32(regs->r[15], regs->r[0]);
    // 0x8c0dcb38: mov.w 0x8c0dcb64,r2
    regs->r[2] = (uint32_t)(1172);
    // 0x8c0dcb3a: mov.l @(r0,r2),r0
    regs->r[0] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c0dcb3c: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c0dcb3e: bf 0x8c0dcb54
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c0dcb54; }
L_8c0dcb40:
    // block 0x8c0dcb40 fp mode pr=? sz=?
    // 0x8c0dcb40: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0dcb42: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0dcb44: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0dcb46: shll r2
    regs->t = regs->r[2] >> 31; regs->r[2] <<= 1;
    // 0x8c0dcb48: mov.w 0x8c0dcb66,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0dcb4a: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c0dcb4c: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0dcb4e: mov.w @r2,r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2]))));
    // 0x8c0dcb50: or #32,r0
    regs->r[0] |= 32u;
    // 0x8c0dcb52: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    regs->cycles += 10;
L_8c0dcb54:
    // block 0x8c0dcb54 fp mode pr=? sz=?
    // 0x8c0dcb54: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c0dcb56: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0BCA26: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0bca26(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0bca26:
    // block 0x8c0bca26 fp mode pr=? sz=?
    // 0x8c0bca26: add #-4,r15
    regs->r[15] += (uint32_t)((-4));
    // 0x8c0bca28: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0bca2a: add #2,r2
    regs->r[2] += (uint32_t)(2);
    // 0x8c0bca2c: mov.w r4,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[4]));
    // 0x8c0bca2e: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c0bca30: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0bca32: mov.l 0x8c0bca54,r1
    regs->r[1] = 0x8c35b058u;
    // 0x8c0bca34: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c0bca36: mov.b r0,@(1,r15)
    hal_mem_write8(regs->r[15] + 1u, (uint8_t)(regs->r[0]));
    // 0x8c0bca38: mov.b @(1,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 1u))));
    // 0x8c0bca3a: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0bca3c: mov.w 0x8c0bca4c,r3
    regs->r[3] = (uint32_t)(152);
    // 0x8c0bca3e: mulu.w r3,r0
    regs->macl = (regs->r[0] & 0xffffu) * (regs->r[3] & 0xffffu);
    // 0x8c0bca40: sts macl,r0
    regs->r[0] = regs->macl;
    // 0x8c0bca42: mov.l 0x8c0bca58,r2
    regs->r[2] = 0x8c35b1fcu;
    // 0x8c0bca44: mov.l @(r0,r2),r0
    regs->r[0] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c0bca46: add #4,r15
    regs->r[15] += (uint32_t)(4);
    regs->cycles += 19u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C07FFD8: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c07ffd8(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c07ffd8:
    // block 0x8c07ffd8 fp mode pr=? sz=?
    // 0x8c07ffd8: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c07ffda: add #-16,r15
    regs->r[15] += (uint32_t)((-16));
    // 0x8c07ffdc: mov.l r4,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[4]);
    // 0x8c07ffde: mov.l 0x8c08002c,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c07ffe0: mov.w r0,@(8,r15)
    hal_mem_write16(regs->r[15] + 8u, (uint16_t)(regs->r[0]));
    // 0x8c07ffe2: mov.l @(12,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07ffe4: mov.w 0x8c080024,r2
    regs->r[2] = (uint32_t)(1024);
    // 0x8c07ffe6: mov.w 0x8c080026,r0
    regs->r[0] = (uint32_t)(1172);
    // 0x8c07ffe8: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07ffea: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c07ffec: bf 0x8c080012
    regs->cycles += 11;
    if (!regs->t) { regs->cycles += 1; goto L_8c080012; }
L_8c07ffee:
    // block 0x8c07ffee fp mode pr=? sz=?
    // 0x8c07ffee: mov.l @(12,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07fff0: mov.w 0x8c080028,r1
    regs->r[1] = (uint32_t)(1168);
    // 0x8c07fff2: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c07fff4: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c07fff6: bf 0x8c080012
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c080012; }
L_8c07fff8:
    // block 0x8c07fff8 fp mode pr=? sz=?
    // 0x8c07fff8: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c07fffa: mov #3,r6
    regs->r[6] = (uint32_t)(3);
    // 0x8c07fffc: mov.l 0x8c080030,r5
    regs->r[5] = 0x8c12a2a8u;
    // 0x8c07fffe: mov.l @(12,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080000: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c080004u;
        // 0x8c080002: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080004:;
    // 0x8c080004: mov.l r0,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[0]);
    // 0x8c080006: mov.w r0,@(8,r15)
    hal_mem_write16(regs->r[15] + 8u, (uint16_t)(regs->r[0]));
    // 0x8c080008: mov.w @(8,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 8u))));
    // 0x8c08000a: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c08000c: mov.l 0x8c08002c,r3
    regs->r[3] = 0x0000ffffu;
    // 0x8c08000e: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c080010: bt 0x8c080012
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c080012; }
L_8c080012:
    // block 0x8c080012 fp mode pr=? sz=?
    // 0x8c080012: mov.w @(8,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 8u))));
    // 0x8c080014: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c080016: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080034: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080034(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080034:
    // block 0x8c080034 fp mode pr=? sz=?
    // 0x8c080034: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080036: add #-4,r15
    regs->r[15] += (uint32_t)((-4));
    // 0x8c080038: mov.l r4,@r15
    hal_mem_write32(regs->r[15], regs->r[4]);
    // 0x8c08003a: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c08003c: mov.w 0x8c0800a0,r3
    regs->r[3] = (uint32_t)(8192);
    // 0x8c08003e: mov.w 0x8c0800a2,r0
    regs->r[0] = (uint32_t)(1168);
    // 0x8c080040: mov.l @(r0,r2),r1
    regs->r[1] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c080042: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c080044: bt 0x8c080054
    regs->cycles += 9;
    if (regs->t) { regs->cycles += 1; goto L_8c080054; }
L_8c080046:
    // block 0x8c080046 fp mode pr=? sz=?
    // 0x8c080046: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c080048: bsr 0x8c080120
    regs->cycles += 3;
    {
        regs->pr = 0x8c08004cu;
        // 0x8c08004a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080120u, regs);
        }
    }
L_8c08004c:;
    // 0x8c08004c: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c08004e: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c080054:
    // block 0x8c080054 fp mode pr=? sz=?
    // 0x8c080054: mov.l @r15,r0
    regs->r[0] = hal_mem_read32(regs->r[15]);
    // 0x8c080056: mov.w 0x8c0800a4,r1
    regs->r[1] = (uint32_t)(1164);
    // 0x8c080058: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c08005a: tst #32,r0
    regs->t = (regs->r[0] & 32u) == 0;
    // 0x8c08005c: bt 0x8c08006c
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c08006c; }
L_8c08005e:
    // block 0x8c08005e fp mode pr=? sz=?
    // 0x8c08005e: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c080060: bsr 0x8c08026c
    regs->cycles += 3;
    {
        regs->pr = 0x8c080064u;
        // 0x8c080062: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c08026cu, regs);
        }
    }
L_8c080064:;
    // 0x8c080064: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c080066: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c08006c:
    // block 0x8c08006c fp mode pr=? sz=?
    // 0x8c08006c: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c08006e: mov.w 0x8c0800a6,r0
    regs->r[0] = (uint32_t)(4096);
    // 0x8c080070: mov.w 0x8c0800a4,r3
    regs->r[3] = (uint32_t)(1164);
    // 0x8c080072: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c080074: mov.l @r3,r2
    regs->r[2] = hal_mem_read32(regs->r[3]);
    // 0x8c080076: tst r0,r2
    regs->t = (regs->r[2] & regs->r[0]) == 0;
    // 0x8c080078: bt 0x8c080088
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c080088; }
L_8c08007a:
    // block 0x8c08007a fp mode pr=? sz=?
    // 0x8c08007a: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c08007c: bsr 0x8c0803d8
    regs->cycles += 3;
    {
        regs->pr = 0x8c080080u;
        // 0x8c08007e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0803d8u, regs);
        }
    }
L_8c080080:;
    // 0x8c080080: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c080082: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c080088:
    // block 0x8c080088 fp mode pr=? sz=?
    // 0x8c080088: mov.l @r15,r0
    regs->r[0] = hal_mem_read32(regs->r[15]);
    // 0x8c08008a: mov.w 0x8c0800a4,r2
    regs->r[2] = (uint32_t)(1164);
    // 0x8c08008c: mov.l @(r0,r2),r0
    regs->r[0] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c08008e: tst #16,r0
    regs->t = (regs->r[0] & 16u) == 0;
    // 0x8c080090: bt 0x8c0800a8
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0800a8; }
L_8c080092:
    // block 0x8c080092 fp mode pr=? sz=?
    // 0x8c080092: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c080094: bsr 0x8c080488
    regs->cycles += 3;
    {
        regs->pr = 0x8c080098u;
        // 0x8c080096: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080488u, regs);
        }
    }
L_8c080098:;
    // 0x8c080098: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c08009a: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0800a8:
    // block 0x8c0800a8 fp mode pr=? sz=?
    // 0x8c0800a8: mov.l @r15,r0
    regs->r[0] = hal_mem_read32(regs->r[15]);
    // 0x8c0800aa: mov.w 0x8c080114,r3
    regs->r[3] = (uint32_t)(1164);
    // 0x8c0800ac: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0800ae: tst #8,r0
    regs->t = (regs->r[0] & 8u) == 0;
    // 0x8c0800b0: bt 0x8c0800c0
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0800c0; }
L_8c0800b2:
    // block 0x8c0800b2 fp mode pr=? sz=?
    // 0x8c0800b2: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c0800b4: bsr 0x8c080534
    regs->cycles += 3;
    {
        regs->pr = 0x8c0800b8u;
        // 0x8c0800b6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080534u, regs);
        }
    }
L_8c0800b8:;
    // 0x8c0800b8: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c0800ba: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0800c0:
    // block 0x8c0800c0 fp mode pr=? sz=?
    // 0x8c0800c0: mov.l @r15,r0
    regs->r[0] = hal_mem_read32(regs->r[15]);
    // 0x8c0800c2: mov.w 0x8c080114,r1
    regs->r[1] = (uint32_t)(1164);
    // 0x8c0800c4: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c0800c6: tst #4,r0
    regs->t = (regs->r[0] & 4u) == 0;
    // 0x8c0800c8: bt 0x8c0800d8
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0800d8; }
L_8c0800ca:
    // block 0x8c0800ca fp mode pr=? sz=?
    // 0x8c0800ca: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c0800cc: bsr 0x8c0805e0
    regs->cycles += 3;
    {
        regs->pr = 0x8c0800d0u;
        // 0x8c0800ce: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0805e0u, regs);
        }
    }
L_8c0800d0:;
    // 0x8c0800d0: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c0800d2: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0800d8:
    // block 0x8c0800d8 fp mode pr=? sz=?
    // 0x8c0800d8: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c0800da: mov.l 0x8c080118,r0
    regs->r[0] = 0x00380000u;
    // 0x8c0800dc: mov.w 0x8c080114,r3
    regs->r[3] = (uint32_t)(1164);
    // 0x8c0800de: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0800e0: mov.l @r3,r2
    regs->r[2] = hal_mem_read32(regs->r[3]);
    // 0x8c0800e2: tst r0,r2
    regs->t = (regs->r[2] & regs->r[0]) == 0;
    // 0x8c0800e4: bt 0x8c0800f4
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0800f4; }
L_8c0800e6:
    // block 0x8c0800e6 fp mode pr=? sz=?
    // 0x8c0800e6: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c0800e8: bsr 0x8c080688
    regs->cycles += 3;
    {
        regs->pr = 0x8c0800ecu;
        // 0x8c0800ea: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080688u, regs);
        }
    }
L_8c0800ec:;
    // 0x8c0800ec: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c0800ee: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0800f4:
    // block 0x8c0800f4 fp mode pr=? sz=?
    // 0x8c0800f4: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c0800f6: bsr 0x8c080764
    regs->cycles += 3;
    {
        regs->pr = 0x8c0800fau;
        // 0x8c0800f8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080764u, regs);
        }
    }
L_8c0800fa:;
    // 0x8c0800fa: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c0800fc: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080842: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080842(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080842:
    // block 0x8c080842 fp mode pr=? sz=?
    // 0x8c080842: mov.l r8,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->r[8]);
    // 0x8c080844: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080846: add #-8,r15
    regs->r[15] += (uint32_t)((-8));
    // 0x8c080848: mov.l r4,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[4]);
    // 0x8c08084a: mov.l 0x8c0808b4,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c08084c: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c08084e: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080850: mov.w 0x8c0808aa,r3
    regs->r[3] = (uint32_t)(512);
    // 0x8c080852: mov.w 0x8c0808ac,r0
    regs->r[0] = (uint32_t)(1172);
    // 0x8c080854: mov.l @(r0,r2),r1
    regs->r[1] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c080856: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c080858: bf 0x8c08085e
    regs->cycles += 12;
    if (!regs->t) { regs->cycles += 1; goto L_8c08085e; }
L_8c08085a:
    // block 0x8c08085a fp mode pr=? sz=?
    // 0x8c08085a: bra 0x8c080a1a
    regs->cycles += 2;
    {
        // 0x8c08085c: nop (delay slot)
        goto L_8c080a1a;
    }
L_8c08085e:
    // block 0x8c08085e fp mode pr=? sz=?
    // 0x8c08085e: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080860: mov.w 0x8c0808ae,r1
    regs->r[1] = (uint32_t)(1024);
    // 0x8c080862: mov.w 0x8c0808ac,r0
    regs->r[0] = (uint32_t)(1172);
    // 0x8c080864: mov.l @(r0,r2),r2
    regs->r[2] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c080866: tst r1,r2
    regs->t = (regs->r[2] & regs->r[1]) == 0;
    // 0x8c080868: bf 0x8c08086e
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c08086e; }
L_8c08086a:
    // block 0x8c08086a fp mode pr=? sz=?
    // 0x8c08086a: bra 0x8c080a1a
    regs->cycles += 2;
    {
        // 0x8c08086c: nop (delay slot)
        goto L_8c080a1a;
    }
L_8c08086e:
    // block 0x8c08086e fp mode pr=? sz=?
    // 0x8c08086e: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080870: mov.w 0x8c0808b0,r0
    regs->r[0] = (uint32_t)(1265);
    // 0x8c080872: mov.b @(r0,r3),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[3] + regs->r[0]))));
    // 0x8c080874: cmp/pz r2
    regs->t = (int32_t)(regs->r[2]) >= 0;
    // 0x8c080876: bf 0x8c08088c
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c08088c; }
L_8c080878:
    // block 0x8c080878 fp mode pr=? sz=?
    // 0x8c080878: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c08087a: mov #8,r6
    regs->r[6] = (uint32_t)(8);
    // 0x8c08087c: mov.l 0x8c0808b8,r5
    regs->r[5] = 0x8c12a1e8u;
    // 0x8c08087e: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080880: mov.l 0x8c0808bc,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c080882: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c080886u;
        // 0x8c080884: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080886:;
    // 0x8c080886: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c080888: bra 0x8c0808de
    regs->cycles += 3;
    {
        // 0x8c08088a: nop (delay slot)
        goto L_8c0808de;
    }
L_8c08088c:
    // block 0x8c08088c fp mode pr=? sz=?
    // 0x8c08088c: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c08088e: mov.w 0x8c0808b2,r0
    regs->r[0] = (uint32_t)(1266);
    // 0x8c080890: mov.b @(r0,r2),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c080892: cmp/pz r3
    regs->t = (int32_t)(regs->r[3]) >= 0;
    // 0x8c080894: bf 0x8c0808c4
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c0808c4; }
L_8c080896:
    // block 0x8c080896 fp mode pr=? sz=?
    // 0x8c080896: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080898: mov #8,r6
    regs->r[6] = (uint32_t)(8);
    // 0x8c08089a: mov.l 0x8c0808c0,r5
    regs->r[5] = 0x8c12a128u;
    // 0x8c08089c: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c08089e: mov.l 0x8c0808bc,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c0808a0: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c0808a4u;
        // 0x8c0808a2: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c0808a4:;
    // 0x8c0808a4: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c0808a6: bra 0x8c0808de
    regs->cycles += 3;
    {
        // 0x8c0808a8: nop (delay slot)
        goto L_8c0808de;
    }
L_8c0808c4:
    // block 0x8c0808c4 fp mode pr=? sz=?
    // 0x8c0808c4: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0808c6: mov.w 0x8c080942,r0
    regs->r[0] = (uint32_t)(1267);
    // 0x8c0808c8: mov.b @(r0,r2),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c0808ca: cmp/pz r3
    regs->t = (int32_t)(regs->r[3]) >= 0;
    // 0x8c0808cc: bf 0x8c0808de
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c0808de; }
L_8c0808ce:
    // block 0x8c0808ce fp mode pr=? sz=?
    // 0x8c0808ce: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c0808d0: mov #7,r6
    regs->r[6] = (uint32_t)(7);
    // 0x8c0808d2: mov.l 0x8c08094c,r5
    regs->r[5] = 0x8c12a080u;
    // 0x8c0808d4: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0808d6: mov.l 0x8c080950,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c0808d8: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c0808dcu;
        // 0x8c0808da: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c0808dc:;
    // 0x8c0808dc: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 1;
L_8c0808de:
    // block 0x8c0808de fp mode pr=? sz=?
    // 0x8c0808de: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0808e0: mov.l 0x8c080954,r2
    regs->r[2] = 0x08000000u;
    // 0x8c0808e2: mov.w 0x8c080944,r0
    regs->r[0] = (uint32_t)(1172);
    // 0x8c0808e4: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0808e6: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c0808e8: bt 0x8c0808ee
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0808ee; }
L_8c0808ea:
    // block 0x8c0808ea fp mode pr=? sz=?
    // 0x8c0808ea: bra 0x8c080a1a
    regs->cycles += 2;
    {
        // 0x8c0808ec: nop (delay slot)
        goto L_8c080a1a;
    }
L_8c0808ee:
    // block 0x8c0808ee fp mode pr=? sz=?
    // 0x8c0808ee: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0808f0: mov.w 0x8c080946,r1
    regs->r[1] = (uint32_t)(1184);
    // 0x8c0808f2: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c0808f4: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c0808f6: bt 0x8c080918
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080918; }
L_8c0808f8:
    // block 0x8c0808f8 fp mode pr=? sz=?
    // 0x8c0808f8: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0808fa: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0808fc: mov.w 0x8c080948,r2
    regs->r[2] = (uint32_t)(922);
    // 0x8c0808fe: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c080900: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    // 0x8c080902: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080904: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c080906: mov.w 0x8c08094a,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c080908: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c08090a: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c08090c: bsr 0x8c080828
    regs->cycles += 12;
    {
        regs->pr = 0x8c080910u;
        // 0x8c08090e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080828u, regs);
        }
    }
L_8c080910:;
    // 0x8c080910: mov #61,r0
    regs->r[0] = (uint32_t)(61);
    // 0x8c080912: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c080914: bra 0x8c080a1a
    regs->cycles += 4;
    {
        // 0x8c080916: nop (delay slot)
        goto L_8c080a1a;
    }
L_8c080918:
    // block 0x8c080918 fp mode pr=? sz=?
    // 0x8c080918: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c08091a: mov.w 0x8c080946,r3
    regs->r[3] = (uint32_t)(1184);
    // 0x8c08091c: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c08091e: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c080920: bt 0x8c080958
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080958; }
L_8c080922:
    // block 0x8c080922 fp mode pr=? sz=?
    // 0x8c080922: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080924: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080926: mov.w 0x8c080948,r1
    regs->r[1] = (uint32_t)(922);
    // 0x8c080928: add r2,r1
    regs->r[1] += regs->r[2];
    // 0x8c08092a: mov.w r0,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[0]));
    // 0x8c08092c: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c08092e: mov #0,r1
    regs->r[1] = (uint32_t)(0);
    // 0x8c080930: mov.w 0x8c08094a,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c080932: mov.w r1,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c080934: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080936: bsr 0x8c080828
    regs->cycles += 12;
    {
        regs->pr = 0x8c08093au;
        // 0x8c080938: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080828u, regs);
        }
    }
L_8c08093a:;
    // 0x8c08093a: mov #62,r0
    regs->r[0] = (uint32_t)(62);
    // 0x8c08093c: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c08093e: bra 0x8c080a1a
    regs->cycles += 4;
    {
        // 0x8c080940: nop (delay slot)
        goto L_8c080a1a;
    }
L_8c080958:
    // block 0x8c080958 fp mode pr=? sz=?
    // 0x8c080958: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c08095a: mov.w 0x8c0809c8,r2
    regs->r[2] = (uint32_t)(1184);
    // 0x8c08095c: mov.l @(r0,r2),r0
    regs->r[0] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c08095e: tst #4,r0
    regs->t = (regs->r[0] & 4u) == 0;
    // 0x8c080960: bt 0x8c080982
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080982; }
L_8c080962:
    // block 0x8c080962 fp mode pr=? sz=?
    // 0x8c080962: mov.l @(4,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080964: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080966: mov.w 0x8c0809ca,r3
    regs->r[3] = (uint32_t)(922);
    // 0x8c080968: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c08096a: mov.w r0,@r3
    hal_mem_write16(regs->r[3], (uint16_t)(regs->r[0]));
    // 0x8c08096c: mov.l @(4,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c08096e: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c080970: mov.w 0x8c0809cc,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c080972: mov.w r3,@(r0,r1)
    hal_mem_write16(regs->r[1] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c080974: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080976: bsr 0x8c080828
    regs->cycles += 12;
    {
        regs->pr = 0x8c08097au;
        // 0x8c080978: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080828u, regs);
        }
    }
L_8c08097a:;
    // 0x8c08097a: mov.w 0x8c0809ce,r0
    regs->r[0] = (uint32_t)(167);
    // 0x8c08097c: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c08097e: bra 0x8c080a1a
    regs->cycles += 4;
    {
        // 0x8c080980: nop (delay slot)
        goto L_8c080a1a;
    }
L_8c080982:
    // block 0x8c080982 fp mode pr=? sz=?
    // 0x8c080982: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080984: mov.w 0x8c0809c8,r1
    regs->r[1] = (uint32_t)(1184);
    // 0x8c080986: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c080988: tst #8,r0
    regs->t = (regs->r[0] & 8u) == 0;
    // 0x8c08098a: bt 0x8c0809d8
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0809d8; }
L_8c08098c:
    // block 0x8c08098c fp mode pr=? sz=?
    // 0x8c08098c: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c08098e: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080990: mov.w 0x8c0809ca,r2
    regs->r[2] = (uint32_t)(922);
    // 0x8c080992: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c080994: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    // 0x8c080996: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080998: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c08099a: mov.w 0x8c0809cc,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c08099c: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c08099e: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0809a0: mov.w 0x8c0809d0,r8
    regs->r[8] = (uint32_t)(1287);
    // 0x8c0809a2: add r3,r8
    regs->r[8] += regs->r[3];
    // 0x8c0809a4: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c0809a6: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0809a8: mov.w 0x8c0809d2,r2
    regs->r[2] = (uint32_t)(220);
    // 0x8c0809aa: mov.l @(r0,r2),r0
    regs->r[0] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c0809ac: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c0809ae: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0809b0: shlr2 r4
    regs->r[4] >>= 2;
    // 0x8c0809b2: mov.l 0x8c0809d4,r3
    regs->r[3] = 0x8c0a3cacu;
    // 0x8c0809b4: jsr @r3
    regs->cycles += 22;
    {
        regs->pr = 0x8c0809b8u;
        // 0x8c0809b6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3cacu, regs);
        }
    }
L_8c0809b8:;
    // 0x8c0809b8: mov.b r0,@r8
    hal_mem_write8(regs->r[8], (uint8_t)(regs->r[0]));
    // 0x8c0809ba: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0809bc: bsr 0x8c080828
    regs->cycles += 4;
    {
        regs->pr = 0x8c0809c0u;
        // 0x8c0809be: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080828u, regs);
        }
    }
L_8c0809c0:;
    // 0x8c0809c0: mov #70,r0
    regs->r[0] = (uint32_t)(70);
    // 0x8c0809c2: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c0809c4: bra 0x8c080a1a
    regs->cycles += 4;
    {
        // 0x8c0809c6: nop (delay slot)
        goto L_8c080a1a;
    }
L_8c0809d8:
    // block 0x8c0809d8 fp mode pr=? sz=?
    // 0x8c0809d8: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0809da: mov.w 0x8c080a56,r3
    regs->r[3] = (uint32_t)(1184);
    // 0x8c0809dc: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0809de: tst #16,r0
    regs->t = (regs->r[0] & 16u) == 0;
    // 0x8c0809e0: bt 0x8c080a1a
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080a1a; }
L_8c0809e2:
    // block 0x8c0809e2 fp mode pr=? sz=?
    // 0x8c0809e2: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0809e4: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0809e6: mov.w 0x8c080a58,r1
    regs->r[1] = (uint32_t)(922);
    // 0x8c0809e8: add r2,r1
    regs->r[1] += regs->r[2];
    // 0x8c0809ea: mov.w r0,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[0]));
    // 0x8c0809ec: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0809ee: mov #0,r1
    regs->r[1] = (uint32_t)(0);
    // 0x8c0809f0: mov.w 0x8c080a5a,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c0809f2: mov.w r1,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c0809f4: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0809f6: mov.w 0x8c080a5c,r8
    regs->r[8] = (uint32_t)(1287);
    // 0x8c0809f8: add r2,r8
    regs->r[8] += regs->r[2];
    // 0x8c0809fa: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c0809fc: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0809fe: mov.w 0x8c080a5e,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c080a00: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c080a02: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c080a04: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c080a06: shlr2 r4
    regs->r[4] >>= 2;
    // 0x8c080a08: mov.l 0x8c080a60,r2
    regs->r[2] = 0x8c0a3cacu;
    // 0x8c080a0a: jsr @r2
    regs->cycles += 22;
    {
        regs->pr = 0x8c080a0eu;
        // 0x8c080a0c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3cacu, regs);
        }
    }
L_8c080a0e:;
    // 0x8c080a0e: mov.b r0,@r8
    hal_mem_write8(regs->r[8], (uint8_t)(regs->r[0]));
    // 0x8c080a10: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080a12: bsr 0x8c080828
    regs->cycles += 4;
    {
        regs->pr = 0x8c080a16u;
        // 0x8c080a14: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080828u, regs);
        }
    }
L_8c080a16:;
    // 0x8c080a16: mov #70,r0
    regs->r[0] = (uint32_t)(70);
    // 0x8c080a18: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    regs->cycles += 2;
L_8c080a1a:
    // block 0x8c080a1a fp mode pr=? sz=?
    // 0x8c080a1a: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c080a1c: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080a1e: mov.l 0x8c080a64,r3
    regs->r[3] = 0x0000ffffu;
    // 0x8c080a20: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c080a22: bt 0x8c080a40
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080a40; }
L_8c080a24:
    // block 0x8c080a24 fp mode pr=? sz=?
    // 0x8c080a24: mov.l @(4,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080a26: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c080a28: mov.w 0x8c080a58,r0
    regs->r[0] = (uint32_t)(922);
    // 0x8c080a2a: mov.w r2,@(r0,r1)
    hal_mem_write16(regs->r[1] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c080a2c: mov.l @(4,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080a2e: mov #8,r2
    regs->r[2] = (uint32_t)(8);
    // 0x8c080a30: mov.w 0x8c080a5a,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c080a32: mov.w r2,@(r0,r1)
    hal_mem_write16(regs->r[1] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c080a34: mov #8,r6
    regs->r[6] = (uint32_t)(8);
    // 0x8c080a36: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c080a38: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080a3a: mov.l 0x8c080a68,r2
    regs->r[2] = 0x8c07914eu;
    // 0x8c080a3c: jsr @r2
    regs->cycles += 14;
    {
        regs->pr = 0x8c080a40u;
        // 0x8c080a3e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07914eu, regs);
        }
    }
L_8c080a40:
    // block 0x8c080a40 fp mode pr=? sz=?
    // 0x8c080a40: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c080a42: add #8,r15
    regs->r[15] += (uint32_t)(8);
    // 0x8c080a44: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    // 0x8c080a46: mov.l @r15+,r8
    regs->r[8] = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080A6C: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080a6c(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080a6c:
    // block 0x8c080a6c fp mode pr=? sz=?
    // 0x8c080a6c: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080a6e: add #-76,r15
    regs->r[15] += (uint32_t)((-76));
    // 0x8c080a70: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c080a72: add #72,r3
    regs->r[3] += (uint32_t)(72);
    // 0x8c080a74: mov.l r4,@r3
    hal_mem_write32(regs->r[3], regs->r[4]);
    // 0x8c080a76: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c080a78: mov.l r2,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[2]);
    // 0x8c080a7a: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080a7c: mov.l @(r0,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080a7e: mov.w 0x8c080b08,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c080a80: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c080a82: mov.l 0x8c080b20,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c080a84: jsr @r3
    regs->cycles += 14;
    {
        regs->pr = 0x8c080a88u;
        // 0x8c080a86: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c080a88:;
    // 0x8c080a88: mov.l r0,@r15
    hal_mem_write32(regs->r[15], regs->r[0]);
    // 0x8c080a8a: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080a8c: mov.l @(r0,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080a8e: mov.w 0x8c080b0a,r0
    regs->r[0] = (uint32_t)(1308);
    // 0x8c080a90: mov.l @(r0,r3),r2
    regs->r[2] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c080a92: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080a94: mov.l r2,@(r0,r15)
    hal_mem_write32(regs->r[15] + regs->r[0], regs->r[2]);
    // 0x8c080a96: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080a98: mov.l @(r0,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080a9a: mov.w 0x8c080b0c,r1
    regs->r[1] = (uint32_t)(1172);
    // 0x8c080a9c: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c080a9e: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c080aa0: bf 0x8c080aa6
    regs->cycles += 13;
    if (!regs->t) { regs->cycles += 1; goto L_8c080aa6; }
L_8c080aa2:
    // block 0x8c080aa2 fp mode pr=? sz=?
    // 0x8c080aa2: bra 0x8c080ca4
    regs->cycles += 2;
    {
        // 0x8c080aa4: nop (delay slot)
        goto L_8c080ca4;
    }
L_8c080aa6:
    // block 0x8c080aa6 fp mode pr=? sz=?
    // 0x8c080aa6: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080aa8: mov.l @(r0,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080aaa: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c080aac: bf 0x8c080ab2
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; goto L_8c080ab2; }
L_8c080aae:
    // block 0x8c080aae fp mode pr=? sz=?
    // 0x8c080aae: bra 0x8c080ca4
    regs->cycles += 2;
    {
        // 0x8c080ab0: nop (delay slot)
        goto L_8c080ca4;
    }
L_8c080ab2:
    // block 0x8c080ab2 fp mode pr=? sz=?
    // 0x8c080ab2: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080ab4: mov.l @(r0,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080ab6: mov.w 0x8c080b0e,r0
    regs->r[0] = (uint32_t)(932);
    // 0x8c080ab8: mov.w @(r0,r3),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + regs->r[0]))));
    // 0x8c080aba: extu.w r2,r2
    regs->r[2] = regs->r[2] & 0xffffu;
    // 0x8c080abc: mov.w 0x8c080b10,r3
    regs->r[3] = (uint32_t)(256);
    // 0x8c080abe: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c080ac0: bt 0x8c080ac6
    regs->cycles += 8;
    if (regs->t) { regs->cycles += 1; goto L_8c080ac6; }
L_8c080ac2:
    // block 0x8c080ac2 fp mode pr=? sz=?
    // 0x8c080ac2: bra 0x8c080ca4
    regs->cycles += 2;
    {
        // 0x8c080ac4: nop (delay slot)
        goto L_8c080ca4;
    }
L_8c080ac6:
    // block 0x8c080ac6 fp mode pr=? sz=?
    // 0x8c080ac6: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080ac8: mov.l @(r0,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080aca: mov.w 0x8c080b12,r1
    regs->r[1] = (uint32_t)(16384);
    // 0x8c080acc: mov.w 0x8c080b14,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c080ace: mov.l @(r0,r2),r2
    regs->r[2] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c080ad0: tst r1,r2
    regs->t = (regs->r[2] & regs->r[1]) == 0;
    // 0x8c080ad2: bf 0x8c080ad8
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c080ad8; }
L_8c080ad4:
    // block 0x8c080ad4 fp mode pr=? sz=?
    // 0x8c080ad4: bra 0x8c080ca4
    regs->cycles += 2;
    {
        // 0x8c080ad6: nop (delay slot)
        goto L_8c080ca4;
    }
L_8c080ad8:
    // block 0x8c080ad8 fp mode pr=? sz=?
    // 0x8c080ad8: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080ada: mov.l @(r0,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080adc: mov.w 0x8c080b16,r2
    regs->r[2] = (uint32_t)(647);
    // 0x8c080ade: mov.b @(r0,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c080ae0: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c080ae2: tst #4,r0
    regs->t = (regs->r[0] & 4u) == 0;
    // 0x8c080ae4: bt 0x8c080b5a
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c080b5a; }
L_8c080ae6:
    // block 0x8c080ae6 fp mode pr=? sz=?
    // 0x8c080ae6: mov #4,r5
    regs->r[5] = (uint32_t)(4);
    // 0x8c080ae8: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c080aea: mov.l 0x8c080b24,r3
    regs->r[3] = 0x8c07a210u;
    // 0x8c080aec: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c080af0u;
        // 0x8c080aee: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a210u, regs);
        }
    }
L_8c080af0:;
    // 0x8c080af0: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080af2: mov.l @(r0,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080af4: mov.w 0x8c080b18,r3
    regs->r[3] = (uint32_t)(288);
    // 0x8c080af6: mov.w 0x8c080b1a,r0
    regs->r[0] = (uint32_t)(1292);
    // 0x8c080af8: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c080afa: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080afc: mov.l @(r0,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080afe: mov.w 0x8c080b1c,r3
    regs->r[3] = (uint32_t)(290);
    // 0x8c080b00: mov.w 0x8c080b1a,r0
    regs->r[0] = (uint32_t)(1292);
    // 0x8c080b02: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c080b04: bra 0x8c080b28
    regs->cycles += 12;
    {
        // 0x8c080b06: nop (delay slot)
        goto L_8c080b28;
    }
L_8c080b28:
    // block 0x8c080b28 fp mode pr=? sz=?
    // 0x8c080b28: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080b2a: mov.l @(r0,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080b2c: mov.w 0x8c080b84,r3
    regs->r[3] = (uint32_t)(290);
    // 0x8c080b2e: mov.w 0x8c080b86,r0
    regs->r[0] = (uint32_t)(240);
    // 0x8c080b30: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c080b32: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080b34: mov.l @(r0,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080b36: mov.l 0x8c080b8c,r3
    regs->r[3] = 0x8c0aaf3cu;
    // 0x8c080b38: jsr @r3
    regs->cycles += 10;
    {
        regs->pr = 0x8c080b3cu;
        // 0x8c080b3a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0aaf3cu, regs);
        }
    }
L_8c080b3c:;
    // 0x8c080b3c: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080b3e: mov.l @(r0,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080b40: mov.l 0x8c080b8c,r3
    regs->r[3] = 0x8c0aaf3cu;
    // 0x8c080b42: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c080b46u;
        // 0x8c080b44: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0aaf3cu, regs);
        }
    }
L_8c080b46:;
    // 0x8c080b46: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080b48: mov.l @(r0,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080b4a: mov.l 0x8c080b90,r3
    regs->r[3] = 0x8c06e3a8u;
    // 0x8c080b4c: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c080b50u;
        // 0x8c080b4e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c06e3a8u, regs);
        }
    }
L_8c080b50:;
    // 0x8c080b50: mov.w 0x8c080b88,r0
    regs->r[0] = (uint32_t)(288);
    // 0x8c080b52: add #76,r15
    regs->r[15] += (uint32_t)(76);
    // 0x8c080b54: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c080b5a:
    // block 0x8c080b5a fp mode pr=? sz=?
    // 0x8c080b5a: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c080b5c: mov #5,r5
    regs->r[5] = (uint32_t)(5);
    // 0x8c080b5e: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c080b60: mov.l 0x8c080b94,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c080b62: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c080b66u;
        // 0x8c080b64: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c080b66:;
    // 0x8c080b66: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080b68: mov.l r0,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[0]);
    // 0x8c080b6a: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c080b6c: mov.l r3,@(16,r15)
    hal_mem_write32(regs->r[15] + 16u, regs->r[3]);
    // 0x8c080b6e: bra 0x8c080c98
    regs->cycles += 6;
    {
        // 0x8c080b70: nop (delay slot)
        goto L_8c080c98;
    }
L_8c080b72:
    // block 0x8c080b72 fp mode pr=? sz=?
    // 0x8c080b72: mov.l @(16,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c080b74: mov #60,r0
    regs->r[0] = (uint32_t)(60);
    // 0x8c080b76: mov.b r1,@(r0,r15)
    hal_mem_write8(regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]));
    // 0x8c080b78: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c080b7a: mov.l r3,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[3]);
    // 0x8c080b7c: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c080b7e: mov.l r2,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[2]);
    // 0x8c080b80: bra 0x8c080c8a
    regs->cycles += 9;
    {
        // 0x8c080b82: nop (delay slot)
        goto L_8c080c8a;
    }
L_8c080b98:
    // block 0x8c080b98 fp mode pr=? sz=?
    // 0x8c080b98: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080b9a: mov.l @(r0,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080b9c: mov #28,r3
    regs->r[3] = (uint32_t)(28);
    // 0x8c080b9e: mov.l @(12,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080ba0: mul.l r3,r2
    regs->macl = regs->r[2] * regs->r[3];
    // 0x8c080ba2: sts macl,r3
    regs->r[3] = regs->macl;
    // 0x8c080ba4: mov.w 0x8c080c2a,r2
    regs->r[2] = (uint32_t)(944);
    // 0x8c080ba6: add r2,r0
    regs->r[0] += regs->r[2];
    // 0x8c080ba8: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c080baa: mov.w @(22,r0),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0] + 22u))));
    // 0x8c080bac: mov.w r0,@(28,r15)
    hal_mem_write16(regs->r[15] + 28u, (uint16_t)(regs->r[0]));
    // 0x8c080bae: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080bb0: mov.l @(r0,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080bb2: mov #28,r3
    regs->r[3] = (uint32_t)(28);
    // 0x8c080bb4: mov.l @(12,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080bb6: mul.l r3,r1
    regs->macl = regs->r[1] * regs->r[3];
    // 0x8c080bb8: sts macl,r3
    regs->r[3] = regs->macl;
    // 0x8c080bba: mov.w 0x8c080c2a,r1
    regs->r[1] = (uint32_t)(944);
    // 0x8c080bbc: add r1,r0
    regs->r[0] += regs->r[1];
    // 0x8c080bbe: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c080bc0: mov.w @(22,r0),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0] + 22u))));
    // 0x8c080bc2: mov.w r0,@(26,r15)
    hal_mem_write16(regs->r[15] + 26u, (uint16_t)(regs->r[0]));
    // 0x8c080bc4: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080bc6: mov.l @(r0,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080bc8: mov #28,r3
    regs->r[3] = (uint32_t)(28);
    // 0x8c080bca: mov.l @(12,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080bcc: mul.l r3,r2
    regs->macl = regs->r[2] * regs->r[3];
    // 0x8c080bce: sts macl,r3
    regs->r[3] = regs->macl;
    // 0x8c080bd0: mov.w 0x8c080c2a,r2
    regs->r[2] = (uint32_t)(944);
    // 0x8c080bd2: add r2,r0
    regs->r[0] += regs->r[2];
    // 0x8c080bd4: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c080bd6: mov #24,r3
    regs->r[3] = (uint32_t)(24);
    // 0x8c080bd8: mov.b @(r0,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[3] + regs->r[0]))));
    // 0x8c080bda: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c080bdc: mov.w r0,@(24,r15)
    hal_mem_write16(regs->r[15] + 24u, (uint16_t)(regs->r[0]));
    // 0x8c080bde: mov #2,r1
    regs->r[1] = (uint32_t)(2);
    // 0x8c080be0: mov #34,r0
    regs->r[0] = (uint32_t)(34);
    // 0x8c080be2: mov.w r1,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c080be4: mov #0,r1
    regs->r[1] = (uint32_t)(0);
    // 0x8c080be6: mov #32,r0
    regs->r[0] = (uint32_t)(32);
    // 0x8c080be8: mov.w r1,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c080bea: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080bec: mov.l @(r0,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080bee: mov #28,r0
    regs->r[0] = (uint32_t)(28);
    // 0x8c080bf0: mov.l @(12,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080bf2: mul.l r0,r3
    regs->macl = regs->r[3] * regs->r[0];
    // 0x8c080bf4: sts macl,r3
    regs->r[3] = regs->macl;
    // 0x8c080bf6: mov.w 0x8c080c2a,r2
    regs->r[2] = (uint32_t)(944);
    // 0x8c080bf8: add r2,r1
    regs->r[1] += regs->r[2];
    // 0x8c080bfa: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c080bfc: mov.w @(10,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 10u))));
    // 0x8c080bfe: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c080c00: add #64,r1
    regs->r[1] += (uint32_t)(64);
    // 0x8c080c02: mov.l @r1,r3
    regs->r[3] = hal_mem_read32(regs->r[1]);
    // 0x8c080c04: mov.w 0x8c080c2c,r1
    regs->r[1] = (uint32_t)(236);
    // 0x8c080c06: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c080c08: mov.w @r1,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1]))));
    // 0x8c080c0a: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c080c0c: bt 0x8c080c12
    regs->cycles += 59;
    if (regs->t) { regs->cycles += 1; goto L_8c080c12; }
L_8c080c0e:
    // block 0x8c080c0e fp mode pr=? sz=?
    // 0x8c080c0e: bra 0x8c080c84
    regs->cycles += 2;
    {
        // 0x8c080c10: nop (delay slot)
        goto L_8c080c84;
    }
L_8c080c12:
    // block 0x8c080c12 fp mode pr=? sz=?
    // 0x8c080c12: mov r15,r5
    regs->r[5] = regs->r[15];
    // 0x8c080c14: add #20,r5
    regs->r[5] += (uint32_t)(20);
    // 0x8c080c16: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080c18: mov.l @(r0,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080c1a: mov.l 0x8c080c30,r3
    regs->r[3] = 0x8c07dd9cu;
    // 0x8c080c1c: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c080c20u;
        // 0x8c080c1e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07dd9cu, regs);
        }
    }
L_8c080c20:;
    // 0x8c080c20: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c080c22: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c080c24: bf 0x8c080c34
    regs->cycles += 3;
    if (!regs->t) { regs->cycles += 1; goto L_8c080c34; }
L_8c080c26:
    // block 0x8c080c26 fp mode pr=? sz=?
    // 0x8c080c26: bra 0x8c080c84
    regs->cycles += 2;
    {
        // 0x8c080c28: nop (delay slot)
        goto L_8c080c84;
    }
L_8c080c34:
    // block 0x8c080c34 fp mode pr=? sz=?
    // 0x8c080c34: mov #4,r5
    regs->r[5] = (uint32_t)(4);
    // 0x8c080c36: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c080c38: mov.l 0x8c080cc0,r3
    regs->r[3] = 0x8c07a210u;
    // 0x8c080c3a: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c080c3eu;
        // 0x8c080c3c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a210u, regs);
        }
    }
L_8c080c3e:;
    // 0x8c080c3e: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080c40: mov.l @(r0,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080c42: mov.w 0x8c080cb6,r3
    regs->r[3] = (uint32_t)(288);
    // 0x8c080c44: mov.w 0x8c080cb8,r0
    regs->r[0] = (uint32_t)(1292);
    // 0x8c080c46: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c080c48: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080c4a: mov.l @(r0,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080c4c: mov.w 0x8c080cba,r3
    regs->r[3] = (uint32_t)(290);
    // 0x8c080c4e: mov.w 0x8c080cb8,r0
    regs->r[0] = (uint32_t)(1292);
    // 0x8c080c50: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c080c52: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080c54: mov.l @(r0,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080c56: mov.w 0x8c080cba,r3
    regs->r[3] = (uint32_t)(290);
    // 0x8c080c58: mov.w 0x8c080cbc,r0
    regs->r[0] = (uint32_t)(240);
    // 0x8c080c5a: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c080c5c: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c080c5e: mov.l @(r0,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080c60: mov.l 0x8c080cc4,r3
    regs->r[3] = 0x8c0aaf3cu;
    // 0x8c080c62: jsr @r3
    regs->cycles += 20;
    {
        regs->pr = 0x8c080c66u;
        // 0x8c080c64: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0aaf3cu, regs);
        }
    }
L_8c080c66:;
    // 0x8c080c66: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080c68: mov.l @(r0,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080c6a: mov.l 0x8c080cc4,r3
    regs->r[3] = 0x8c0aaf3cu;
    // 0x8c080c6c: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c080c70u;
        // 0x8c080c6e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0aaf3cu, regs);
        }
    }
L_8c080c70:;
    // 0x8c080c70: mov #64,r0
    regs->r[0] = (uint32_t)(64);
    // 0x8c080c72: mov.l @(r0,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c080c74: mov.l 0x8c080cc8,r3
    regs->r[3] = 0x8c06e3a8u;
    // 0x8c080c76: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c080c7au;
        // 0x8c080c78: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c06e3a8u, regs);
        }
    }
L_8c080c7a:;
    // 0x8c080c7a: mov.w 0x8c080cb6,r0
    regs->r[0] = (uint32_t)(288);
    // 0x8c080c7c: add #76,r15
    regs->r[15] += (uint32_t)(76);
    // 0x8c080c7e: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c080c84:
    // block 0x8c080c84 fp mode pr=? sz=?
    // 0x8c080c84: mov.l @(12,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080c86: add #1,r2
    regs->r[2] += (uint32_t)(1);
    // 0x8c080c88: mov.l r2,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[2]);
    regs->cycles += 3;
L_8c080c8a:
    // block 0x8c080c8a fp mode pr=? sz=?
    // 0x8c080c8a: mov #2,r3
    regs->r[3] = (uint32_t)(2);
    // 0x8c080c8c: mov.l @(12,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080c8e: cmp/ge r3,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[3]);
    // 0x8c080c90: bf 0x8c080b98
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c080b98u, regs); goto L_8c080b98; }
L_8c080c92:
    // block 0x8c080c92 fp mode pr=? sz=?
    // 0x8c080c92: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c080c94: add #1,r3
    regs->r[3] += (uint32_t)(1);
    // 0x8c080c96: mov.l r3,@(16,r15)
    hal_mem_write32(regs->r[15] + 16u, regs->r[3]);
    regs->cycles += 3;
L_8c080c98:
    // block 0x8c080c98 fp mode pr=? sz=?
    // 0x8c080c98: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080c9a: mov.l @(16,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c080c9c: cmp/ge r2,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[2]);
    // 0x8c080c9e: bt 0x8c080ca4
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c080ca4; }
L_8c080ca0:
    // block 0x8c080ca0 fp mode pr=? sz=?
    // 0x8c080ca0: bra 0x8c080b72
    regs->cycles += 2;
    {
        // 0x8c080ca2: nop (delay slot)
        if (calls->poll) calls->poll(calls->context, 0x8c080b72u, regs); goto L_8c080b72;
    }
L_8c080ca4:
    // block 0x8c080ca4 fp mode pr=? sz=?
    // 0x8c080ca4: mov.l 0x8c080ccc,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c080ca6: add #76,r15
    regs->r[15] += (uint32_t)(76);
    // 0x8c080ca8: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080CD0: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080cd0(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080cd0:
    // block 0x8c080cd0 fp mode pr=? sz=?
    // 0x8c080cd0: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080cd2: add #-8,r15
    regs->r[15] += (uint32_t)((-8));
    // 0x8c080cd4: mov.l r4,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[4]);
    // 0x8c080cd6: mov.l 0x8c080d04,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c080cd8: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c080cda: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080cdc: mov #2,r6
    regs->r[6] = (uint32_t)(2);
    // 0x8c080cde: mov.l 0x8c080d08,r5
    regs->r[5] = 0x8c12a338u;
    // 0x8c080ce0: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080ce2: mov.l 0x8c080d0c,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c080ce4: jsr @r3
    regs->cycles += 12;
    {
        regs->pr = 0x8c080ce8u;
        // 0x8c080ce6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080ce8:;
    // 0x8c080ce8: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c080cea: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080cec: mov.l 0x8c080d04,r3
    regs->r[3] = 0x0000ffffu;
    // 0x8c080cee: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c080cf0: bt 0x8c080cf2
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080cf2; }
L_8c080cf2:
    // block 0x8c080cf2 fp mode pr=? sz=?
    // 0x8c080cf2: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c080cf4: add #8,r15
    regs->r[15] += (uint32_t)(8);
    // 0x8c080cf6: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080D10: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080d10(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080d10:
    // block 0x8c080d10 fp mode pr=? sz=?
    // 0x8c080d10: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080d12: add #-16,r15
    regs->r[15] += (uint32_t)((-16));
    // 0x8c080d14: mov.l r4,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[4]);
    // 0x8c080d16: mov.l 0x8c080d70,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c080d18: mov.w r0,@(10,r15)
    hal_mem_write16(regs->r[15] + 10u, (uint16_t)(regs->r[0]));
    // 0x8c080d1a: mov.l @(12,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080d1c: mov.w 0x8c080d6c,r1
    regs->r[1] = (uint32_t)(1168);
    // 0x8c080d1e: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c080d20: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c080d22: bt 0x8c080d5a
    regs->cycles += 10;
    if (regs->t) { regs->cycles += 1; goto L_8c080d5a; }
L_8c080d24:
    // block 0x8c080d24 fp mode pr=? sz=?
    // 0x8c080d24: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080d26: mov #5,r6
    regs->r[6] = (uint32_t)(5);
    // 0x8c080d28: mov.l 0x8c080d74,r5
    regs->r[5] = 0x8c12a368u;
    // 0x8c080d2a: mov.l @(12,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080d2c: mov.l 0x8c080d78,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c080d2e: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c080d32u;
        // 0x8c080d30: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080d32:;
    // 0x8c080d32: mov.l r0,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[0]);
    // 0x8c080d34: mov.w r0,@(10,r15)
    hal_mem_write16(regs->r[15] + 10u, (uint16_t)(regs->r[0]));
    // 0x8c080d36: mov.w @(10,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 10u))));
    // 0x8c080d38: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080d3a: mov.l 0x8c080d70,r3
    regs->r[3] = 0x0000ffffu;
    // 0x8c080d3c: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c080d3e: bt 0x8c080d5a
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c080d5a; }
L_8c080d40:
    // block 0x8c080d40 fp mode pr=? sz=?
    // 0x8c080d40: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080d42: shlr16 r0
    regs->r[0] >>= 16;
    // 0x8c080d44: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c080d46: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080d48: mov.l 0x8c080d7c,r2
    regs->r[2] = 0xffff7ffdu;
    // 0x8c080d4a: tst r2,r0
    regs->t = (regs->r[0] & regs->r[2]) == 0;
    // 0x8c080d4c: bt 0x8c080d5a
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c080d5a; }
L_8c080d4e:
    // block 0x8c080d4e fp mode pr=? sz=?
    // 0x8c080d4e: mov #8,r6
    regs->r[6] = (uint32_t)(8);
    // 0x8c080d50: mov #4,r5
    regs->r[5] = (uint32_t)(4);
    // 0x8c080d52: mov.l @(12,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c080d54: mov.l 0x8c080d80,r2
    regs->r[2] = 0x8c07914eu;
    // 0x8c080d56: jsr @r2
    regs->cycles += 6;
    {
        regs->pr = 0x8c080d5au;
        // 0x8c080d58: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07914eu, regs);
        }
    }
L_8c080d5a:
    // block 0x8c080d5a fp mode pr=? sz=?
    // 0x8c080d5a: mov.w @(10,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 10u))));
    // 0x8c080d5c: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c080d5e: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080D84: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080d84(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080d84:
    // block 0x8c080d84 fp mode pr=? sz=?
    // 0x8c080d84: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080d86: add #-8,r15
    regs->r[15] += (uint32_t)((-8));
    // 0x8c080d88: mov.l r4,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[4]);
    // 0x8c080d8a: mov.l 0x8c080dc4,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c080d8c: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c080d8e: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080d90: mov.w 0x8c080dc2,r1
    regs->r[1] = (uint32_t)(1172);
    // 0x8c080d92: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c080d94: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c080d96: bt 0x8c080db0
    regs->cycles += 10;
    if (regs->t) { regs->cycles += 1; goto L_8c080db0; }
L_8c080d98:
    // block 0x8c080d98 fp mode pr=? sz=?
    // 0x8c080d98: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080d9a: mov #4,r6
    regs->r[6] = (uint32_t)(4);
    // 0x8c080d9c: mov.l 0x8c080dc8,r5
    regs->r[5] = 0x8c12a3e0u;
    // 0x8c080d9e: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080da0: mov.l 0x8c080dcc,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c080da2: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c080da6u;
        // 0x8c080da4: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080da6:;
    // 0x8c080da6: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c080da8: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080daa: mov.l 0x8c080dc4,r3
    regs->r[3] = 0x0000ffffu;
    // 0x8c080dac: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c080dae: bt 0x8c080db0
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080db0; }
L_8c080db0:
    // block 0x8c080db0 fp mode pr=? sz=?
    // 0x8c080db0: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c080db2: add #8,r15
    regs->r[15] += (uint32_t)(8);
    // 0x8c080db4: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080DD0: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080dd0(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080dd0:
    // block 0x8c080dd0 fp mode pr=? sz=?
    // 0x8c080dd0: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080dd2: add #-8,r15
    regs->r[15] += (uint32_t)((-8));
    // 0x8c080dd4: mov.l r4,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[4]);
    // 0x8c080dd6: mov.l 0x8c080dfc,r2
    regs->r[2] = 0x0000ffffu;
    // 0x8c080dd8: mov.w r2,@r15
    hal_mem_write16(regs->r[15], (uint16_t)(regs->r[2]));
    // 0x8c080dda: mov #1,r7
    regs->r[7] = (uint32_t)(1);
    // 0x8c080ddc: mov #1,r6
    regs->r[6] = (uint32_t)(1);
    // 0x8c080dde: mov.l 0x8c080e00,r5
    regs->r[5] = 0x8c12a2f0u;
    // 0x8c080de0: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c080de2: mov.l 0x8c080e04,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c080de4: jsr @r3
    regs->cycles += 12;
    {
        regs->pr = 0x8c080de8u;
        // 0x8c080de6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080de8:;
    // 0x8c080de8: mov.w r0,@r15
    hal_mem_write16(regs->r[15], (uint16_t)(regs->r[0]));
    // 0x8c080dea: add #8,r15
    regs->r[15] += (uint32_t)(8);
    // 0x8c080dec: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0A36EA: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0a36ea(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0a36ea:
    // block 0x8c0a36ea fp mode pr=? sz=?
    // 0x8c0a36ea: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c0a36ec: add #-8,r15
    regs->r[15] += (uint32_t)((-8));
    // 0x8c0a36ee: mov.l r4,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[4]);
    // 0x8c0a36f0: mov.l @(4,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0a36f2: bsr 0x8c0a3668
    regs->cycles += 6;
    {
        regs->pr = 0x8c0a36f6u;
        // 0x8c0a36f4: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3668u, regs);
        }
    }
L_8c0a36f6:;
    // 0x8c0a36f6: mov.l r0,@r15
    hal_mem_write32(regs->r[15], regs->r[0]);
    // 0x8c0a36f8: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0a36fa: bf 0x8c0a3706
    regs->cycles += 3;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a3706; }
L_8c0a36fc:
    // block 0x8c0a36fc fp mode pr=? sz=?
    // 0x8c0a36fc: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0a36fe: add #8,r15
    regs->r[15] += (uint32_t)(8);
    // 0x8c0a3700: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0a3706:
    // block 0x8c0a3706 fp mode pr=? sz=?
    // 0x8c0a3706: mov.l @r15,r0
    regs->r[0] = hal_mem_read32(regs->r[15]);
    // 0x8c0a3708: mov.l @(16,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 16u);
    // 0x8c0a370a: add #8,r15
    regs->r[15] += (uint32_t)(8);
    // 0x8c0a370c: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C07914E: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c07914e(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c07914e:
    // block 0x8c07914e fp mode pr=? sz=?
    // 0x8c07914e: add #-8,r15
    regs->r[15] += (uint32_t)((-8));
    // 0x8c079150: mov.l r4,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[4]);
    // 0x8c079152: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c079154: add #2,r1
    regs->r[1] += (uint32_t)(2);
    // 0x8c079156: mov.w r5,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[5]));
    // 0x8c079158: mov.w r6,@r15
    hal_mem_write16(regs->r[15], (uint16_t)(regs->r[6]));
    // 0x8c07915a: mov.l @(4,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c07915c: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c07915e: mov.w 0x8c079172,r2
    regs->r[2] = (uint32_t)(1272);
    // 0x8c079160: add r1,r2
    regs->r[2] += regs->r[1];
    // 0x8c079162: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    // 0x8c079164: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c079166: mov.w @r15,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15]))));
    // 0x8c079168: mov.w 0x8c079174,r0
    regs->r[0] = (uint32_t)(1270);
    // 0x8c07916a: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07916c: add #8,r15
    regs->r[15] += (uint32_t)(8);
    regs->cycles += 18u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C07A210: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c07a210(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c07a210:
    // block 0x8c07a210 fp mode pr=? sz=?
    // 0x8c07a210: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c07a212: add #-32,r15
    regs->r[15] += (uint32_t)((-32));
    // 0x8c07a214: mov.l r4,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[4]);
    // 0x8c07a216: mov.l r5,@(24,r15)
    hal_mem_write32(regs->r[15] + 24u, regs->r[5]);
    // 0x8c07a218: mov.w 0x8c07a266,r3
    regs->r[3] = (uint32_t)(558);
    // 0x8c07a21a: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07a21c: mul.l r3,r2
    regs->macl = regs->r[2] * regs->r[3];
    // 0x8c07a21e: sts macl,r3
    regs->r[3] = regs->macl;
    // 0x8c07a220: mov.l 0x8c07a26c,r1
    regs->r[1] = 0x8c21408cu;
    // 0x8c07a222: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c07a224: mov.l r3,@(16,r15)
    hal_mem_write32(regs->r[15] + 16u, regs->r[3]);
    // 0x8c07a226: mov r3,r2
    regs->r[2] = regs->r[3];
    // 0x8c07a228: add #28,r2
    regs->r[2] += (uint32_t)(28);
    // 0x8c07a22a: mov.l r2,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[2]);
    // 0x8c07a22c: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a22e: mov.w 0x8c07a268,r2
    regs->r[2] = (uint32_t)(286);
    // 0x8c07a230: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c07a232: mov.l r2,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[2]);
    // 0x8c07a234: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a236: mov.w 0x8c07a26a,r2
    regs->r[2] = (uint32_t)(548);
    // 0x8c07a238: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c07a23a: mov.l r2,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[2]);
    // 0x8c07a23c: mov.l @(28,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07a23e: bsr 0x8c07a1d0
    regs->cycles += 25;
    {
        regs->pr = 0x8c07a242u;
        // 0x8c07a240: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a1d0u, regs);
        }
    }
L_8c07a242:;
    // 0x8c07a242: mov.l @(24,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 24u);
    // 0x8c07a244: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c07a246: bt 0x8c07a25c
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c07a25c; }
L_8c07a248:
    // block 0x8c07a248 fp mode pr=? sz=?
    // 0x8c07a248: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c07a24a: bt 0x8c07a270
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07a270; }
L_8c07a24c:
    // block 0x8c07a24c fp mode pr=? sz=?
    // 0x8c07a24c: cmp/eq #3,r0
    regs->t = regs->r[0] == (uint32_t)(3);
    // 0x8c07a24e: bt 0x8c07a2f0
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07a2f0; }
L_8c07a250:
    // block 0x8c07a250 fp mode pr=? sz=?
    // 0x8c07a250: cmp/eq #4,r0
    regs->t = regs->r[0] == (uint32_t)(4);
    // 0x8c07a252: bt 0x8c07a32c
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07a32c; }
L_8c07a254:
    // block 0x8c07a254 fp mode pr=? sz=?
    // 0x8c07a254: cmp/eq #-1,r0
    regs->t = regs->r[0] == (uint32_t)((-1));
    // 0x8c07a256: bt 0x8c07a338
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07a338; }
L_8c07a258:
    // block 0x8c07a258 fp mode pr=? sz=?
    // 0x8c07a258: bra 0x8c07a33c
    regs->cycles += 2;
    {
        // 0x8c07a25a: nop (delay slot)
        goto L_8c07a33c;
    }
L_8c07a25c:
    // block 0x8c07a25c fp mode pr=? sz=?
    // 0x8c07a25c: mov.l @(28,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07a25e: bsr 0x8c07a40c
    regs->cycles += 3;
    {
        regs->pr = 0x8c07a262u;
        // 0x8c07a260: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a40cu, regs);
        }
    }
L_8c07a262:;
    // 0x8c07a262: bra 0x8c07a3da
    regs->cycles += 2;
    {
        // 0x8c07a264: nop (delay slot)
        goto L_8c07a3da;
    }
L_8c07a270:
    // block 0x8c07a270 fp mode pr=? sz=?
    // 0x8c07a270: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a272: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a274: mov.w @(26,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 26u))));
    // 0x8c07a276: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07a278: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c07a27a: add #28,r3
    regs->r[3] += (uint32_t)(28);
    // 0x8c07a27c: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c07a27e: mov.l r0,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[0]);
    // 0x8c07a280: mov.w @r0,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0]))));
    // 0x8c07a282: mov.w r3,@r15
    hal_mem_write16(regs->r[15], (uint16_t)(regs->r[3]));
    // 0x8c07a284: mov.l @(12,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a286: mov.w @(2,r0),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0] + 2u))));
    // 0x8c07a288: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c07a28a: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a28c: mov r3,r2
    regs->r[2] = regs->r[3];
    // 0x8c07a28e: add #28,r2
    regs->r[2] += (uint32_t)(28);
    // 0x8c07a290: mov.l r2,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[2]);
    // 0x8c07a292: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a294: mov.l r3,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[3]);
    // 0x8c07a296: bra 0x8c07a2b2
    regs->cycles += 21;
    {
        // 0x8c07a298: nop (delay slot)
        goto L_8c07a2b2;
    }
L_8c07a29a:
    // block 0x8c07a29a fp mode pr=? sz=?
    // 0x8c07a29a: mov.l @(12,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a29c: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a29e: mov.w r3,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[3]));
    // 0x8c07a2a0: mov.l @(12,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a2a2: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07a2a4: mov.w r0,@(2,r2)
    hal_mem_write16(regs->r[2] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c07a2a6: mov.l @(12,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a2a8: add #4,r3
    regs->r[3] += (uint32_t)(4);
    // 0x8c07a2aa: mov.l r3,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[3]);
    // 0x8c07a2ac: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a2ae: add #1,r2
    regs->r[2] += (uint32_t)(1);
    // 0x8c07a2b0: mov.l r2,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[2]);
    regs->cycles += 12;
L_8c07a2b2:
    // block 0x8c07a2b2 fp mode pr=? sz=?
    // 0x8c07a2b2: mov #64,r3
    regs->r[3] = (uint32_t)(64);
    // 0x8c07a2b4: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a2b6: cmp/ge r3,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[3]);
    // 0x8c07a2b8: bf 0x8c07a29a
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c07a29au, regs); goto L_8c07a29a; }
L_8c07a2ba:
    // block 0x8c07a2ba fp mode pr=? sz=?
    // 0x8c07a2ba: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a2bc: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c07a2be: mov.w r0,@(26,r3)
    hal_mem_write16(regs->r[3] + 26u, (uint16_t)(regs->r[0]));
    // 0x8c07a2c0: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a2c2: mov r3,r2
    regs->r[2] = regs->r[3];
    // 0x8c07a2c4: add #28,r2
    regs->r[2] += (uint32_t)(28);
    // 0x8c07a2c6: mov.l r2,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[2]);
    // 0x8c07a2c8: mov.l 0x8c07a2e8,r3
    regs->r[3] = 0x00008000u;
    // 0x8c07a2ca: mov.w r3,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[3]));
    // 0x8c07a2cc: mov.l @(12,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a2ce: mov.l 0x8c07a2ec,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c07a2d0: mov.w r0,@(2,r2)
    hal_mem_write16(regs->r[2] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c07a2d2: mov.l @(12,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a2d4: add #4,r3
    regs->r[3] += (uint32_t)(4);
    // 0x8c07a2d6: mov.l r3,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[3]);
    // 0x8c07a2d8: mov.w @r15,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15]))));
    // 0x8c07a2da: mov.w r2,@r3
    hal_mem_write16(regs->r[3], (uint16_t)(regs->r[2]));
    // 0x8c07a2dc: mov.l @(12,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a2de: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c07a2e0: mov.w r0,@(2,r3)
    hal_mem_write16(regs->r[3] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c07a2e2: bra 0x8c07a3da
    regs->cycles += 22;
    {
        // 0x8c07a2e4: nop (delay slot)
        goto L_8c07a3da;
    }
L_8c07a2f0:
    // block 0x8c07a2f0 fp mode pr=? sz=?
    // 0x8c07a2f0: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a2f2: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a2f4: mov.w 0x8c07a350,r0
    regs->r[0] = (uint32_t)(542);
    // 0x8c07a2f6: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c07a2f8: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a2fa: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a2fc: mov.w 0x8c07a352,r0
    regs->r[0] = (uint32_t)(284);
    // 0x8c07a2fe: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c07a300: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c07a302: mov.l r2,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[2]);
    // 0x8c07a304: bra 0x8c07a320
    regs->cycles += 12;
    {
        // 0x8c07a306: nop (delay slot)
        goto L_8c07a320;
    }
L_8c07a308:
    // block 0x8c07a308 fp mode pr=? sz=?
    // 0x8c07a308: mov.l @(8,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07a30a: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a30c: mov.w r3,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[3]));
    // 0x8c07a30e: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07a310: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07a312: mov.w r0,@(2,r2)
    hal_mem_write16(regs->r[2] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c07a314: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07a316: add #4,r3
    regs->r[3] += (uint32_t)(4);
    // 0x8c07a318: mov.l r3,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[3]);
    // 0x8c07a31a: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a31c: add #1,r2
    regs->r[2] += (uint32_t)(1);
    // 0x8c07a31e: mov.l r2,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[2]);
    regs->cycles += 12;
L_8c07a320:
    // block 0x8c07a320 fp mode pr=? sz=?
    // 0x8c07a320: mov #64,r3
    regs->r[3] = (uint32_t)(64);
    // 0x8c07a322: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a324: cmp/ge r3,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[3]);
    // 0x8c07a326: bf 0x8c07a308
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c07a308u, regs); goto L_8c07a308; }
L_8c07a328:
    // block 0x8c07a328 fp mode pr=? sz=?
    // 0x8c07a328: bra 0x8c07a3da
    regs->cycles += 2;
    {
        // 0x8c07a32a: nop (delay slot)
        goto L_8c07a3da;
    }
L_8c07a32c:
    // block 0x8c07a32c fp mode pr=? sz=?
    // 0x8c07a32c: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a32e: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a330: mov.w 0x8c07a350,r0
    regs->r[0] = (uint32_t)(542);
    // 0x8c07a332: mov.w r3,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c07a334: bra 0x8c07a3da
    regs->cycles += 6;
    {
        // 0x8c07a336: nop (delay slot)
        goto L_8c07a3da;
    }
L_8c07a338:
    // block 0x8c07a338 fp mode pr=? sz=?
    // 0x8c07a338: bra 0x8c07a3da
    regs->cycles += 2;
    {
        // 0x8c07a33a: nop (delay slot)
        goto L_8c07a3da;
    }
L_8c07a33c:
    // block 0x8c07a33c fp mode pr=? sz=?
    // 0x8c07a33c: mov.l @(28,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07a33e: bsr 0x8c07a40c
    regs->cycles += 3;
    {
        regs->pr = 0x8c07a342u;
        // 0x8c07a340: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a40cu, regs);
        }
    }
L_8c07a342:;
    // 0x8c07a342: mov.l @(16,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a344: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07a346: mov.w r0,@(26,r2)
    hal_mem_write16(regs->r[2] + 26u, (uint16_t)(regs->r[0]));
    // 0x8c07a348: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a34a: mov.l r3,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[3]);
    // 0x8c07a34c: bra 0x8c07a36c
    regs->cycles += 7;
    {
        // 0x8c07a34e: nop (delay slot)
        goto L_8c07a36c;
    }
L_8c07a354:
    // block 0x8c07a354 fp mode pr=? sz=?
    // 0x8c07a354: mov.l @(12,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a356: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a358: mov.w r3,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[3]));
    // 0x8c07a35a: mov.l @(12,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a35c: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07a35e: mov.w r0,@(2,r2)
    hal_mem_write16(regs->r[2] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c07a360: mov.l @(12,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07a362: add #4,r3
    regs->r[3] += (uint32_t)(4);
    // 0x8c07a364: mov.l r3,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[3]);
    // 0x8c07a366: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a368: add #1,r2
    regs->r[2] += (uint32_t)(1);
    // 0x8c07a36a: mov.l r2,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[2]);
    regs->cycles += 12;
L_8c07a36c:
    // block 0x8c07a36c fp mode pr=? sz=?
    // 0x8c07a36c: mov #64,r3
    regs->r[3] = (uint32_t)(64);
    // 0x8c07a36e: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a370: cmp/ge r3,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[3]);
    // 0x8c07a372: bf 0x8c07a354
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c07a354u, regs); goto L_8c07a354; }
L_8c07a374:
    // block 0x8c07a374 fp mode pr=? sz=?
    // 0x8c07a374: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a376: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c07a378: mov.w 0x8c07a3b4,r0
    regs->r[0] = (uint32_t)(284);
    // 0x8c07a37a: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07a37c: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a37e: mov.l r3,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[3]);
    // 0x8c07a380: bra 0x8c07a39c
    regs->cycles += 8;
    {
        // 0x8c07a382: nop (delay slot)
        goto L_8c07a39c;
    }
L_8c07a384:
    // block 0x8c07a384 fp mode pr=? sz=?
    // 0x8c07a384: mov.l @(8,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07a386: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a388: mov.w r3,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[3]));
    // 0x8c07a38a: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07a38c: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07a38e: mov.w r0,@(2,r2)
    hal_mem_write16(regs->r[2] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c07a390: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07a392: add #4,r3
    regs->r[3] += (uint32_t)(4);
    // 0x8c07a394: mov.l r3,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[3]);
    // 0x8c07a396: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a398: add #1,r2
    regs->r[2] += (uint32_t)(1);
    // 0x8c07a39a: mov.l r2,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[2]);
    regs->cycles += 12;
L_8c07a39c:
    // block 0x8c07a39c fp mode pr=? sz=?
    // 0x8c07a39c: mov #64,r3
    regs->r[3] = (uint32_t)(64);
    // 0x8c07a39e: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a3a0: cmp/ge r3,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[3]);
    // 0x8c07a3a2: bf 0x8c07a384
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c07a384u, regs); goto L_8c07a384; }
L_8c07a3a4:
    // block 0x8c07a3a4 fp mode pr=? sz=?
    // 0x8c07a3a4: mov.l @(16,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c07a3a6: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c07a3a8: mov.w 0x8c07a3b6,r0
    regs->r[0] = (uint32_t)(542);
    // 0x8c07a3aa: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07a3ac: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a3ae: mov.l r3,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[3]);
    // 0x8c07a3b0: bra 0x8c07a3ce
    regs->cycles += 8;
    {
        // 0x8c07a3b2: nop (delay slot)
        goto L_8c07a3ce;
    }
L_8c07a3b8:
    // block 0x8c07a3b8 fp mode pr=? sz=?
    // 0x8c07a3b8: mov.l @(4,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c07a3ba: mov.l @(20,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a3bc: mov.w 0x8c07a402,r2
    regs->r[2] = (uint32_t)(256);
    // 0x8c07a3be: shad r3,r2
    regs->r[2] = uni_shad(regs->r[2], regs->r[3]);
    // 0x8c07a3c0: mov.w r2,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[2]));
    // 0x8c07a3c2: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c07a3c4: add #2,r3
    regs->r[3] += (uint32_t)(2);
    // 0x8c07a3c6: mov.l r3,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[3]);
    // 0x8c07a3c8: mov.l @(20,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a3ca: add #1,r2
    regs->r[2] += (uint32_t)(1);
    // 0x8c07a3cc: mov.l r2,@(20,r15)
    hal_mem_write32(regs->r[15] + 20u, regs->r[2]);
    regs->cycles += 11;
L_8c07a3ce:
    // block 0x8c07a3ce fp mode pr=? sz=?
    // 0x8c07a3ce: mov #4,r3
    regs->r[3] = (uint32_t)(4);
    // 0x8c07a3d0: mov.l @(20,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 20u);
    // 0x8c07a3d2: cmp/ge r3,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[3]);
    // 0x8c07a3d4: bf 0x8c07a3b8
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c07a3b8u, regs); goto L_8c07a3b8; }
L_8c07a3d6:
    // block 0x8c07a3d6 fp mode pr=? sz=?
    // 0x8c07a3d6: bra 0x8c07a3da
    regs->cycles += 2;
    {
        // 0x8c07a3d8: nop (delay slot)
        goto L_8c07a3da;
    }
L_8c07a3da:
    // block 0x8c07a3da fp mode pr=? sz=?
    // 0x8c07a3da: add #32,r15
    regs->r[15] += (uint32_t)(32);
    // 0x8c07a3dc: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C07A3E2: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c07a3e2(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c07a3e2:
    // block 0x8c07a3e2 fp mode pr=? sz=?
    // 0x8c07a3e2: add #-8,r15
    regs->r[15] += (uint32_t)((-8));
    // 0x8c07a3e4: mov.l r4,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[4]);
    // 0x8c07a3e6: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c07a3e8: and #3,r0
    regs->r[0] &= 3u;
    // 0x8c07a3ea: mov.l r0,@r15
    hal_mem_write32(regs->r[15], regs->r[0]);
    // 0x8c07a3ec: mov.w 0x8c07a404,r3
    regs->r[3] = (uint32_t)(512);
    // 0x8c07a3ee: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c07a3f0: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c07a3f2: bt 0x8c07a3fa
    regs->cycles += 9;
    if (regs->t) { regs->cycles += 1; goto L_8c07a3fa; }
L_8c07a3f4:
    // block 0x8c07a3f4 fp mode pr=? sz=?
    // 0x8c07a3f4: mov.l @r15,r2
    regs->r[2] = hal_mem_read32(regs->r[15]);
    // 0x8c07a3f6: add #4,r2
    regs->r[2] += (uint32_t)(4);
    // 0x8c07a3f8: mov.l r2,@r15
    hal_mem_write32(regs->r[15], regs->r[2]);
    regs->cycles += 3;
L_8c07a3fa:
    // block 0x8c07a3fa fp mode pr=? sz=?
    // 0x8c07a3fa: mov.l @r15,r0
    regs->r[0] = hal_mem_read32(regs->r[15]);
    // 0x8c07a3fc: add #8,r15
    regs->r[15] += (uint32_t)(8);
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C07A920: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c07a920(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c07a920:
    // block 0x8c07a920 fp mode pr=? sz=?
    // 0x8c07a920: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c07a922: add #-80,r15
    regs->r[15] += (uint32_t)((-80));
    // 0x8c07a924: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c07a926: add #76,r3
    regs->r[3] += (uint32_t)(76);
    // 0x8c07a928: mov.l r4,@r3
    hal_mem_write32(regs->r[3], regs->r[4]);
    // 0x8c07a92a: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c07a92c: add #72,r2
    regs->r[2] += (uint32_t)(72);
    // 0x8c07a92e: mov.l r5,@r2
    hal_mem_write32(regs->r[2], regs->r[5]);
    // 0x8c07a930: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c07a932: add #68,r3
    regs->r[3] += (uint32_t)(68);
    // 0x8c07a934: mov.l r6,@r3
    hal_mem_write32(regs->r[3], regs->r[6]);
    // 0x8c07a936: mov #76,r0
    regs->r[0] = (uint32_t)(76);
    // 0x8c07a938: mov.l @(r0,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c07a93a: bsr 0x8c07a1d0
    regs->cycles += 15;
    {
        regs->pr = 0x8c07a93eu;
        // 0x8c07a93c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a1d0u, regs);
        }
    }
L_8c07a93e:;
    // 0x8c07a93e: mov.w 0x8c07a98a,r3
    regs->r[3] = (uint32_t)(558);
    // 0x8c07a940: mov #76,r0
    regs->r[0] = (uint32_t)(76);
    // 0x8c07a942: mov.l @(r0,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c07a944: mul.l r3,r2
    regs->macl = regs->r[2] * regs->r[3];
    // 0x8c07a946: sts macl,r3
    regs->r[3] = regs->macl;
    // 0x8c07a948: mov.l 0x8c07a990,r1
    regs->r[1] = 0x8c21408cu;
    // 0x8c07a94a: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c07a94c: mov.l r3,@(32,r15)
    hal_mem_write32(regs->r[15] + 32u, regs->r[3]);
    // 0x8c07a94e: mov.w 0x8c07a98c,r0
    regs->r[0] = (uint32_t)(284);
    // 0x8c07a950: mov.w @(r0,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + regs->r[0]))));
    // 0x8c07a952: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07a954: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c07a956: add #68,r2
    regs->r[2] += (uint32_t)(68);
    // 0x8c07a958: mov.l @r2,r3
    regs->r[3] = hal_mem_read32(regs->r[2]);
    // 0x8c07a95a: sub r3,r0
    regs->r[0] -= regs->r[3];
    // 0x8c07a95c: add #64,r0
    regs->r[0] += (uint32_t)(64);
    // 0x8c07a95e: cmp/pz r0
    regs->t = (int32_t)(regs->r[0]) >= 0;
    // 0x8c07a960: bf 0x8c07a968
    regs->cycles += 18;
    if (!regs->t) { regs->cycles += 1; goto L_8c07a968; }
L_8c07a962:
    // block 0x8c07a962 fp mode pr=? sz=?
    // 0x8c07a962: and #63,r0
    regs->r[0] &= 63u;
    // 0x8c07a964: bra 0x8c07a972
    regs->cycles += 3;
    {
        // 0x8c07a966: nop (delay slot)
        goto L_8c07a972;
    }
L_8c07a968:
    // block 0x8c07a968 fp mode pr=? sz=?
    // 0x8c07a968: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07a96a: add #1,r0
    regs->r[0] += (uint32_t)(1);
    // 0x8c07a96c: and #63,r0
    regs->r[0] &= 63u;
    // 0x8c07a96e: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07a970: add #1,r0
    regs->r[0] += (uint32_t)(1);
    regs->cycles += 5;
L_8c07a972:
    // block 0x8c07a972 fp mode pr=? sz=?
    // 0x8c07a972: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c07a974: add #38,r2
    regs->r[2] += (uint32_t)(38);
    // 0x8c07a976: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    // 0x8c07a978: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07a97a: mov.w @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07a97c: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07a97e: add #63,r0
    regs->r[0] += (uint32_t)(63);
    // 0x8c07a980: cmp/pz r0
    regs->t = (int32_t)(regs->r[0]) >= 0;
    // 0x8c07a982: bf 0x8c07a994
    regs->cycles += 9;
    if (!regs->t) { regs->cycles += 1; goto L_8c07a994; }
L_8c07a984:
    // block 0x8c07a984 fp mode pr=? sz=?
    // 0x8c07a984: and #63,r0
    regs->r[0] &= 63u;
    // 0x8c07a986: bra 0x8c07a99e
    regs->cycles += 3;
    {
        // 0x8c07a988: nop (delay slot)
        goto L_8c07a99e;
    }
L_8c07a994:
    // block 0x8c07a994 fp mode pr=? sz=?
    // 0x8c07a994: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07a996: add #1,r0
    regs->r[0] += (uint32_t)(1);
    // 0x8c07a998: and #63,r0
    regs->r[0] &= 63u;
    // 0x8c07a99a: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07a99c: add #1,r0
    regs->r[0] += (uint32_t)(1);
    regs->cycles += 5;
L_8c07a99e:
    // block 0x8c07a99e fp mode pr=? sz=?
    // 0x8c07a99e: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c07a9a0: add #36,r2
    regs->r[2] += (uint32_t)(36);
    // 0x8c07a9a2: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    // 0x8c07a9a4: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07a9a6: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c07a9a8: mov.w r3,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c07a9aa: mov.l @(32,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 32u);
    // 0x8c07a9ac: mov #36,r0
    regs->r[0] = (uint32_t)(36);
    // 0x8c07a9ae: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07a9b0: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c07a9b2: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c07a9b4: mov.w 0x8c07aa30,r0
    regs->r[0] = (uint32_t)(286);
    // 0x8c07a9b6: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c07a9b8: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c07a9ba: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c07a9bc: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c07a9be: add #42,r2
    regs->r[2] += (uint32_t)(42);
    // 0x8c07a9c0: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    // 0x8c07a9c2: mov.l @(32,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 32u);
    // 0x8c07a9c4: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07a9c6: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07a9c8: extu.w r2,r2
    regs->r[2] = regs->r[2] & 0xffffu;
    // 0x8c07a9ca: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c07a9cc: mov.w 0x8c07aa30,r0
    regs->r[0] = (uint32_t)(286);
    // 0x8c07a9ce: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c07a9d0: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c07a9d2: mov.w @(2,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 2u))));
    // 0x8c07a9d4: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c07a9d6: add #44,r2
    regs->r[2] += (uint32_t)(44);
    // 0x8c07a9d8: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    // 0x8c07a9da: mov #44,r0
    regs->r[0] = (uint32_t)(44);
    // 0x8c07a9dc: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07a9de: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c07a9e0: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07a9e2: xor r3,r2
    regs->r[2] ^= regs->r[3];
    // 0x8c07a9e4: mov #44,r0
    regs->r[0] = (uint32_t)(44);
    // 0x8c07a9e6: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07a9e8: and r3,r2
    regs->r[2] &= regs->r[3];
    // 0x8c07a9ea: mov #46,r0
    regs->r[0] = (uint32_t)(46);
    // 0x8c07a9ec: mov.w r2,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07a9ee: mov #44,r0
    regs->r[0] = (uint32_t)(44);
    // 0x8c07a9f0: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07a9f2: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c07a9f4: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07a9f6: xor r3,r2
    regs->r[2] ^= regs->r[3];
    // 0x8c07a9f8: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c07a9fa: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07a9fc: and r3,r2
    regs->r[2] &= regs->r[3];
    // 0x8c07a9fe: mov #48,r0
    regs->r[0] = (uint32_t)(48);
    // 0x8c07aa00: mov.w r2,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07aa02: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07aa04: mov #52,r0
    regs->r[0] = (uint32_t)(52);
    // 0x8c07aa06: mov.w r3,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c07aa08: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c07aa0a: mov.l r2,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[2]);
    // 0x8c07aa0c: bra 0x8c07aac4
    regs->cycles += 57;
    {
        // 0x8c07aa0e: nop (delay slot)
        goto L_8c07aac4;
    }
L_8c07aa10:
    // block 0x8c07aa10 fp mode pr=? sz=?
    // 0x8c07aa10: mov.l @(32,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 32u);
    // 0x8c07aa12: mov.w 0x8c07aa32,r1
    regs->r[1] = (uint32_t)(284);
    // 0x8c07aa14: mov.w @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1] + regs->r[0]))));
    // 0x8c07aa16: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07aa18: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c07aa1a: add #68,r2
    regs->r[2] += (uint32_t)(68);
    // 0x8c07aa1c: mov.l @r2,r3
    regs->r[3] = hal_mem_read32(regs->r[2]);
    // 0x8c07aa1e: sub r3,r0
    regs->r[0] -= regs->r[3];
    // 0x8c07aa20: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07aa22: sub r2,r0
    regs->r[0] -= regs->r[2];
    // 0x8c07aa24: add #64,r0
    regs->r[0] += (uint32_t)(64);
    // 0x8c07aa26: cmp/pz r0
    regs->t = (int32_t)(regs->r[0]) >= 0;
    // 0x8c07aa28: bf 0x8c07aa34
    regs->cycles += 13;
    if (!regs->t) { regs->cycles += 1; goto L_8c07aa34; }
L_8c07aa2a:
    // block 0x8c07aa2a fp mode pr=? sz=?
    // 0x8c07aa2a: and #63,r0
    regs->r[0] &= 63u;
    // 0x8c07aa2c: bra 0x8c07aa3e
    regs->cycles += 3;
    {
        // 0x8c07aa2e: nop (delay slot)
        goto L_8c07aa3e;
    }
L_8c07aa34:
    // block 0x8c07aa34 fp mode pr=? sz=?
    // 0x8c07aa34: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07aa36: add #1,r0
    regs->r[0] += (uint32_t)(1);
    // 0x8c07aa38: and #63,r0
    regs->r[0] &= 63u;
    // 0x8c07aa3a: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07aa3c: add #1,r0
    regs->r[0] += (uint32_t)(1);
    regs->cycles += 5;
L_8c07aa3e:
    // block 0x8c07aa3e fp mode pr=? sz=?
    // 0x8c07aa3e: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c07aa40: add #38,r3
    regs->r[3] += (uint32_t)(38);
    // 0x8c07aa42: mov.w r0,@r3
    hal_mem_write16(regs->r[3], (uint16_t)(regs->r[0]));
    // 0x8c07aa44: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07aa46: add #63,r0
    regs->r[0] += (uint32_t)(63);
    // 0x8c07aa48: cmp/pz r0
    regs->t = (int32_t)(regs->r[0]) >= 0;
    // 0x8c07aa4a: bf 0x8c07aa52
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c07aa52; }
L_8c07aa4c:
    // block 0x8c07aa4c fp mode pr=? sz=?
    // 0x8c07aa4c: and #63,r0
    regs->r[0] &= 63u;
    // 0x8c07aa4e: bra 0x8c07aa5c
    regs->cycles += 3;
    {
        // 0x8c07aa50: nop (delay slot)
        goto L_8c07aa5c;
    }
L_8c07aa52:
    // block 0x8c07aa52 fp mode pr=? sz=?
    // 0x8c07aa52: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07aa54: add #1,r0
    regs->r[0] += (uint32_t)(1);
    // 0x8c07aa56: and #63,r0
    regs->r[0] &= 63u;
    // 0x8c07aa58: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07aa5a: add #1,r0
    regs->r[0] += (uint32_t)(1);
    regs->cycles += 5;
L_8c07aa5c:
    // block 0x8c07aa5c fp mode pr=? sz=?
    // 0x8c07aa5c: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c07aa5e: add #36,r3
    regs->r[3] += (uint32_t)(36);
    // 0x8c07aa60: mov.w r0,@r3
    hal_mem_write16(regs->r[3], (uint16_t)(regs->r[0]));
    // 0x8c07aa62: mov.l @(32,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 32u);
    // 0x8c07aa64: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c07aa66: add #36,r2
    regs->r[2] += (uint32_t)(36);
    // 0x8c07aa68: mov.w @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2]))));
    // 0x8c07aa6a: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c07aa6c: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c07aa6e: mov.w 0x8c07aaae,r2
    regs->r[2] = (uint32_t)(286);
    // 0x8c07aa70: add r2,r0
    regs->r[0] += regs->r[2];
    // 0x8c07aa72: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c07aa74: mov.w @(2,r0),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0] + 2u))));
    // 0x8c07aa76: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c07aa78: mov.l @(32,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 32u);
    // 0x8c07aa7a: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c07aa7c: add #38,r3
    regs->r[3] += (uint32_t)(38);
    // 0x8c07aa7e: mov.w @r3,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3]))));
    // 0x8c07aa80: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c07aa82: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c07aa84: mov.w 0x8c07aaae,r1
    regs->r[1] = (uint32_t)(286);
    // 0x8c07aa86: add r1,r0
    regs->r[0] += regs->r[1];
    // 0x8c07aa88: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c07aa8a: mov.w @(2,r0),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0] + 2u))));
    // 0x8c07aa8c: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c07aa8e: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c07aa90: mov r0,r3
    regs->r[3] = regs->r[0];
    // 0x8c07aa92: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c07aa94: xor r3,r0
    regs->r[0] ^= regs->r[3];
    // 0x8c07aa96: mov r0,r3
    regs->r[3] = regs->r[0];
    // 0x8c07aa98: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c07aa9a: and r3,r0
    regs->r[0] &= regs->r[3];
    // 0x8c07aa9c: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c07aa9e: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07aaa0: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c07aaa2: bf 0x8c07aab0
    regs->cycles += 36;
    if (!regs->t) { regs->cycles += 1; goto L_8c07aab0; }
L_8c07aaa4:
    // block 0x8c07aaa4 fp mode pr=? sz=?
    // 0x8c07aaa4: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c07aaa6: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c07aaa8: bf 0x8c07aab0
    regs->cycles += 3;
    if (!regs->t) { regs->cycles += 1; goto L_8c07aab0; }
L_8c07aaaa:
    // block 0x8c07aaaa fp mode pr=? sz=?
    // 0x8c07aaaa: bra 0x8c07aacc
    regs->cycles += 2;
    {
        // 0x8c07aaac: nop (delay slot)
        goto L_8c07aacc;
    }
L_8c07aab0:
    // block 0x8c07aab0 fp mode pr=? sz=?
    // 0x8c07aab0: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c07aab2: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07aab4: add #52,r1
    regs->r[1] += (uint32_t)(52);
    // 0x8c07aab6: mov.w @r1,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1]))));
    // 0x8c07aab8: or r0,r3
    regs->r[3] |= regs->r[0];
    // 0x8c07aaba: mov #52,r0
    regs->r[0] = (uint32_t)(52);
    // 0x8c07aabc: mov.w r3,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c07aabe: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07aac0: add #1,r2
    regs->r[2] += (uint32_t)(1);
    // 0x8c07aac2: mov.l r2,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[2]);
    regs->cycles += 10;
L_8c07aac4:
    // block 0x8c07aac4 fp mode pr=? sz=?
    // 0x8c07aac4: mov #2,r3
    regs->r[3] = (uint32_t)(2);
    // 0x8c07aac6: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07aac8: cmp/ge r3,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[3]);
    // 0x8c07aaca: bf 0x8c07aa10
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c07aa10u, regs); goto L_8c07aa10; }
L_8c07aacc:
    // block 0x8c07aacc fp mode pr=? sz=?
    // 0x8c07aacc: mov #72,r0
    regs->r[0] = (uint32_t)(72);
    // 0x8c07aace: mov.l @(r0,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + regs->r[0]);
    // 0x8c07aad0: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c07aad2: bt 0x8c07aaf8
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07aaf8; }
L_8c07aad4:
    // block 0x8c07aad4 fp mode pr=? sz=?
    // 0x8c07aad4: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c07aad6: bt 0x8c07ab04
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07ab04; }
L_8c07aad8:
    // block 0x8c07aad8 fp mode pr=? sz=?
    // 0x8c07aad8: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c07aada: bt 0x8c07ab10
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07ab10; }
L_8c07aadc:
    // block 0x8c07aadc fp mode pr=? sz=?
    // 0x8c07aadc: cmp/eq #3,r0
    regs->t = regs->r[0] == (uint32_t)(3);
    // 0x8c07aade: bt 0x8c07ab1c
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07ab1c; }
L_8c07aae0:
    // block 0x8c07aae0 fp mode pr=? sz=?
    // 0x8c07aae0: cmp/eq #4,r0
    regs->t = regs->r[0] == (uint32_t)(4);
    // 0x8c07aae2: bt 0x8c07ab28
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07ab28; }
L_8c07aae4:
    // block 0x8c07aae4 fp mode pr=? sz=?
    // 0x8c07aae4: cmp/eq #5,r0
    regs->t = regs->r[0] == (uint32_t)(5);
    // 0x8c07aae6: bt 0x8c07ab34
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07ab34; }
L_8c07aae8:
    // block 0x8c07aae8 fp mode pr=? sz=?
    // 0x8c07aae8: cmp/eq #6,r0
    regs->t = regs->r[0] == (uint32_t)(6);
    // 0x8c07aaea: bt 0x8c07ab42
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07ab42; }
L_8c07aaec:
    // block 0x8c07aaec fp mode pr=? sz=?
    // 0x8c07aaec: cmp/eq #7,r0
    regs->t = regs->r[0] == (uint32_t)(7);
    // 0x8c07aaee: bt 0x8c07ab4c
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07ab4c; }
L_8c07aaf0:
    // block 0x8c07aaf0 fp mode pr=? sz=?
    // 0x8c07aaf0: cmp/eq #8,r0
    regs->t = regs->r[0] == (uint32_t)(8);
    // 0x8c07aaf2: bt 0x8c07ab58
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07ab58; }
L_8c07aaf4:
    // block 0x8c07aaf4 fp mode pr=? sz=?
    // 0x8c07aaf4: bra 0x8c07ab64
    regs->cycles += 2;
    {
        // 0x8c07aaf6: nop (delay slot)
        goto L_8c07ab64;
    }
L_8c07aaf8:
    // block 0x8c07aaf8 fp mode pr=? sz=?
    // 0x8c07aaf8: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c07aafa: mov.w @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07aafc: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07aafe: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ab04:
    // block 0x8c07ab04 fp mode pr=? sz=?
    // 0x8c07ab04: mov #44,r0
    regs->r[0] = (uint32_t)(44);
    // 0x8c07ab06: mov.w @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07ab08: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07ab0a: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ab10:
    // block 0x8c07ab10 fp mode pr=? sz=?
    // 0x8c07ab10: mov #46,r0
    regs->r[0] = (uint32_t)(46);
    // 0x8c07ab12: mov.w @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07ab14: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07ab16: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ab1c:
    // block 0x8c07ab1c fp mode pr=? sz=?
    // 0x8c07ab1c: mov #48,r0
    regs->r[0] = (uint32_t)(48);
    // 0x8c07ab1e: mov.w @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07ab20: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07ab22: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ab28:
    // block 0x8c07ab28 fp mode pr=? sz=?
    // 0x8c07ab28: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c07ab2a: mov.w @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07ab2c: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07ab2e: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ab34:
    // block 0x8c07ab34 fp mode pr=? sz=?
    // 0x8c07ab34: mov.l @(32,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 32u);
    // 0x8c07ab36: mov.w 0x8c07ab76,r1
    regs->r[1] = (uint32_t)(542);
    // 0x8c07ab38: mov.w @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1] + regs->r[0]))));
    // 0x8c07ab3a: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07ab3c: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 7u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ab42:
    // block 0x8c07ab42 fp mode pr=? sz=?
    // 0x8c07ab42: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07ab44: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07ab46: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ab4c:
    // block 0x8c07ab4c fp mode pr=? sz=?
    // 0x8c07ab4c: mov #50,r0
    regs->r[0] = (uint32_t)(50);
    // 0x8c07ab4e: mov.w @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07ab50: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07ab52: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ab58:
    // block 0x8c07ab58 fp mode pr=? sz=?
    // 0x8c07ab58: mov #52,r0
    regs->r[0] = (uint32_t)(52);
    // 0x8c07ab5a: mov.w @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07ab5c: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07ab5e: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ab64:
    // block 0x8c07ab64 fp mode pr=? sz=?
    // 0x8c07ab64: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07ab66: add #80,r15
    regs->r[15] += (uint32_t)(80);
    // 0x8c07ab68: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C07DD9C: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c07dd9c(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c07dd9c:
    // block 0x8c07dd9c fp mode pr=? sz=?
    // 0x8c07dd9c: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c07dd9e: add #-16,r15
    regs->r[15] += (uint32_t)((-16));
    // 0x8c07dda0: mov.l r4,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[4]);
    // 0x8c07dda2: mov.l r5,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[5]);
    // 0x8c07dda4: mov.l @(12,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07dda6: mov.w 0x8c07de08,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c07dda8: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c07ddaa: mov.l 0x8c07de10,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c07ddac: jsr @r3
    regs->cycles += 10;
    {
        regs->pr = 0x8c07ddb0u;
        // 0x8c07ddae: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c07ddb0:;
    // 0x8c07ddb0: mov.l r0,@r15
    hal_mem_write32(regs->r[15], regs->r[0]);
    // 0x8c07ddb2: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07ddb4: mov.w @(28,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 28u))));
    // 0x8c07ddb6: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07ddb8: mov.w 0x8c07de0a,r3
    regs->r[3] = (uint32_t)(256);
    // 0x8c07ddba: tst r3,r0
    regs->t = (regs->r[0] & regs->r[3]) == 0;
    // 0x8c07ddbc: bt 0x8c07ddd2
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c07ddd2; }
L_8c07ddbe:
    // block 0x8c07ddbe fp mode pr=? sz=?
    // 0x8c07ddbe: mov.l @(8,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07ddc0: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c07ddc2: mov.b @(r0,r1),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c07ddc4: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c07ddc6: bt 0x8c07ddd2
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07ddd2; }
L_8c07ddc8:
    // block 0x8c07ddc8 fp mode pr=? sz=?
    // 0x8c07ddc8: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07ddca: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c07ddcc: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07ddd2:
    // block 0x8c07ddd2 fp mode pr=? sz=?
    // 0x8c07ddd2: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07ddd4: mov.w @(12,r0),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0] + 12u))));
    // 0x8c07ddd6: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07ddd8: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c07ddda: bt 0x8c07ddec
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07ddec; }
L_8c07dddc:
    // block 0x8c07dddc fp mode pr=? sz=?
    // 0x8c07dddc: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c07ddde: bt 0x8c07de18
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07de18; }
L_8c07dde0:
    // block 0x8c07dde0 fp mode pr=? sz=?
    // 0x8c07dde0: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c07dde2: bt 0x8c07de34
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07de34; }
L_8c07dde4:
    // block 0x8c07dde4 fp mode pr=? sz=?
    // 0x8c07dde4: cmp/eq #3,r0
    regs->t = regs->r[0] == (uint32_t)(3);
    // 0x8c07dde6: bt 0x8c07de50
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c07de50; }
L_8c07dde8:
    // block 0x8c07dde8 fp mode pr=? sz=?
    // 0x8c07dde8: bra 0x8c07de6e
    regs->cycles += 2;
    {
        // 0x8c07ddea: nop (delay slot)
        goto L_8c07de6e;
    }
L_8c07ddec:
    // block 0x8c07ddec fp mode pr=? sz=?
    // 0x8c07ddec: mov.l @(8,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07ddee: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c07ddf0: mov.b @(r0,r6),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[6] + regs->r[0]))));
    // 0x8c07ddf2: extu.b r6,r6
    regs->r[6] = regs->r[6] & 0xffu;
    // 0x8c07ddf4: mov #2,r5
    regs->r[5] = (uint32_t)(2);
    // 0x8c07ddf6: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c07ddf8: mov.l 0x8c07de14,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07ddfa: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c07ddfeu;
        // 0x8c07ddfc: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07ddfe:;
    // 0x8c07ddfe: mov.w 0x8c07de0c,r2
    regs->r[2] = (uint32_t)(16128);
    // 0x8c07de00: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c07de02: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c07de04: bra 0x8c07de6e
    regs->cycles += 5;
    {
        // 0x8c07de06: nop (delay slot)
        goto L_8c07de6e;
    }
L_8c07de18:
    // block 0x8c07de18 fp mode pr=? sz=?
    // 0x8c07de18: mov.l @(8,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07de1a: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c07de1c: mov.b @(r0,r6),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[6] + regs->r[0]))));
    // 0x8c07de1e: extu.b r6,r6
    regs->r[6] = regs->r[6] & 0xffu;
    // 0x8c07de20: mov #3,r5
    regs->r[5] = (uint32_t)(3);
    // 0x8c07de22: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c07de24: mov.l 0x8c07dea0,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07de26: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c07de2au;
        // 0x8c07de28: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07de2a:;
    // 0x8c07de2a: mov.w 0x8c07de9c,r2
    regs->r[2] = (uint32_t)(16128);
    // 0x8c07de2c: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c07de2e: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c07de30: bra 0x8c07de6e
    regs->cycles += 5;
    {
        // 0x8c07de32: nop (delay slot)
        goto L_8c07de6e;
    }
L_8c07de34:
    // block 0x8c07de34 fp mode pr=? sz=?
    // 0x8c07de34: mov.l @(8,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07de36: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c07de38: mov.b @(r0,r6),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[6] + regs->r[0]))));
    // 0x8c07de3a: extu.b r6,r6
    regs->r[6] = regs->r[6] & 0xffu;
    // 0x8c07de3c: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07de3e: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c07de40: mov.l 0x8c07dea0,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07de42: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c07de46u;
        // 0x8c07de44: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07de46:;
    // 0x8c07de46: mov.w 0x8c07de9c,r2
    regs->r[2] = (uint32_t)(16128);
    // 0x8c07de48: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c07de4a: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c07de4c: bra 0x8c07de6e
    regs->cycles += 5;
    {
        // 0x8c07de4e: nop (delay slot)
        goto L_8c07de6e;
    }
L_8c07de50:
    // block 0x8c07de50 fp mode pr=? sz=?
    // 0x8c07de50: mov.l @(8,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07de52: mov #40,r0
    regs->r[0] = (uint32_t)(40);
    // 0x8c07de54: mov.b @(r0,r6),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[6] + regs->r[0]))));
    // 0x8c07de56: extu.b r6,r6
    regs->r[6] = regs->r[6] & 0xffu;
    // 0x8c07de58: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07de5a: mov.l @r15,r4
    regs->r[4] = hal_mem_read32(regs->r[15]);
    // 0x8c07de5c: mov.l 0x8c07dea0,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07de5e: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c07de62u;
        // 0x8c07de60: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07de62:;
    // 0x8c07de62: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07de64: mov.w 0x8c07de9c,r2
    regs->r[2] = (uint32_t)(16128);
    // 0x8c07de66: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c07de68: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c07de6a: bra 0x8c07de6e
    regs->cycles += 6;
    {
        // 0x8c07de6c: nop (delay slot)
        goto L_8c07de6e;
    }
L_8c07de6e:
    // block 0x8c07de6e fp mode pr=? sz=?
    // 0x8c07de6e: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07de70: mov.w @(14,r0),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0] + 14u))));
    // 0x8c07de72: and #2,r0
    regs->r[0] &= 2u;
    // 0x8c07de74: mov r0,r7
    regs->r[7] = regs->r[0];
    // 0x8c07de76: mov.l @(8,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07de78: mov.w @(6,r6),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[6] + 6u))));
    // 0x8c07de7a: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c07de7c: mov.l @(8,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07de7e: mov.w @(8,r5),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[5] + 8u))));
    // 0x8c07de80: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c07de82: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c07de84: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c07de86: mov.l 0x8c07dea4,r3
    regs->r[3] = 0x8c07bf58u;
    // 0x8c07de88: jsr @r3
    regs->cycles += 15;
    {
        regs->pr = 0x8c07de8cu;
        // 0x8c07de8a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07bf58u, regs);
        }
    }
L_8c07de8c:;
    // 0x8c07de8c: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c07de8e: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C07F724: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c07f724(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c07f724:
    // block 0x8c07f724 fp mode pr=? sz=?
    // 0x8c07f724: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c07f726: add #-64,r15
    regs->r[15] += (uint32_t)((-64));
    // 0x8c07f728: mov.l r4,@(60,r15)
    hal_mem_write32(regs->r[15] + 60u, regs->r[4]);
    // 0x8c07f72a: mov.l r5,@(56,r15)
    hal_mem_write32(regs->r[15] + 56u, regs->r[5]);
    // 0x8c07f72c: mov.l r6,@(52,r15)
    hal_mem_write32(regs->r[15] + 52u, regs->r[6]);
    // 0x8c07f72e: mov.l r7,@(48,r15)
    hal_mem_write32(regs->r[15] + 48u, regs->r[7]);
    // 0x8c07f730: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07f732: mov.w r0,@(26,r15)
    hal_mem_write16(regs->r[15] + 26u, (uint16_t)(regs->r[0]));
    // 0x8c07f734: mov.w 0x8c07f77c,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c07f736: mov #19,r0
    regs->r[0] = (uint32_t)(19);
    // 0x8c07f738: mov.b r3,@(r0,r15)
    hal_mem_write8(regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]));
    // 0x8c07f73a: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c07f73c: mov.w r0,@(16,r15)
    hal_mem_write16(regs->r[15] + 16u, (uint16_t)(regs->r[0]));
    // 0x8c07f73e: mov.l @(60,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f740: mov.w 0x8c07f77e,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c07f742: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c07f744: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c07f746: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c07f748: mov.l r0,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[0]);
    // 0x8c07f74a: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f74c: mov.w 0x8c07f77e,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c07f74e: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c07f750: mov.l 0x8c07f784,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c07f752: jsr @r3
    regs->cycles += 25;
    {
        regs->pr = 0x8c07f756u;
        // 0x8c07f754: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c07f756:;
    // 0x8c07f756: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c07f758: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f75a: mov.w 0x8c07f780,r0
    regs->r[0] = (uint32_t)(1278);
    // 0x8c07f75c: mov.w @(r0,r3),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + regs->r[0]))));
    // 0x8c07f75e: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c07f760: bt 0x8c07f76c
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c07f76c; }
L_8c07f762:
    // block 0x8c07f762 fp mode pr=? sz=?
    // 0x8c07f762: mov.l 0x8c07f788,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c07f764: add #64,r15
    regs->r[15] += (uint32_t)(64);
    // 0x8c07f766: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07f76c:
    // block 0x8c07f76c fp mode pr=? sz=?
    // 0x8c07f76c: mov.l @(48,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 48u);
    // 0x8c07f76e: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c07f770: bt 0x8c07f78c
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c07f78c; }
L_8c07f772:
    // block 0x8c07f772 fp mode pr=? sz=?
    // 0x8c07f772: mov #1,r3
    regs->r[3] = (uint32_t)(1);
    // 0x8c07f774: mov #34,r0
    regs->r[0] = (uint32_t)(34);
    // 0x8c07f776: mov.w r3,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c07f778: bra 0x8c07f79e
    regs->cycles += 5;
    {
        // 0x8c07f77a: nop (delay slot)
        goto L_8c07f79e;
    }
L_8c07f78c:
    // block 0x8c07f78c fp mode pr=? sz=?
    // 0x8c07f78c: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c07f78e: mov #5,r5
    regs->r[5] = (uint32_t)(5);
    // 0x8c07f790: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07f792: mov.l 0x8c07f84c,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07f794: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c07f798u;
        // 0x8c07f796: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07f798:;
    // 0x8c07f798: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f79a: add #34,r1
    regs->r[1] += (uint32_t)(34);
    // 0x8c07f79c: mov.w r0,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[0]));
    regs->cycles += 3;
L_8c07f79e:
    // block 0x8c07f79e fp mode pr=? sz=?
    // 0x8c07f79e: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f7a0: mov.w 0x8c07f842,r2
    regs->r[2] = (uint32_t)(8192);
    // 0x8c07f7a2: mov.w 0x8c07f844,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c07f7a4: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07f7a6: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c07f7a8: bf 0x8c07f7ba
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f7ba; }
L_8c07f7aa:
    // block 0x8c07f7aa fp mode pr=? sz=?
    // 0x8c07f7aa: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f7ac: mov.w 0x8c07f846,r1
    regs->r[1] = (uint32_t)((-3073));
    // 0x8c07f7ae: mov.w 0x8c07f844,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c07f7b0: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07f7b2: and r1,r0
    regs->r[0] &= regs->r[1];
    // 0x8c07f7b4: mov.w 0x8c07f844,r2
    regs->r[2] = (uint32_t)(1176);
    // 0x8c07f7b6: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c07f7b8: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    regs->cycles += 8;
L_8c07f7ba:
    // block 0x8c07f7ba fp mode pr=? sz=?
    // 0x8c07f7ba: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07f7bc: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07f7be: mov.w r3,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c07f7c0: bra 0x8c07fe4a
    regs->cycles += 5;
    {
        // 0x8c07f7c2: nop (delay slot)
        goto L_8c07fe4a;
    }
L_8c07f7c4:
    // block 0x8c07f7c4 fp mode pr=? sz=?
    // 0x8c07f7c4: mov.l @(56,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 56u);
    // 0x8c07f7c6: mov.l r1,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[1]);
    // 0x8c07f7c8: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07f7ca: mov.w @(r0,r15),r6
    regs->r[6] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07f7cc: extu.w r6,r6
    regs->r[6] = regs->r[6] & 0xffffu;
    // 0x8c07f7ce: mov #8,r5
    regs->r[5] = (uint32_t)(8);
    // 0x8c07f7d0: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07f7d2: mov.l 0x8c07f84c,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07f7d4: jsr @r3
    regs->cycles += 10;
    {
        regs->pr = 0x8c07f7d8u;
        // 0x8c07f7d6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07f7d8:;
    // 0x8c07f7d8: mov.w 0x8c07f848,r2
    regs->r[2] = (uint32_t)(16128);
    // 0x8c07f7da: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c07f7dc: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f7de: add #44,r1
    regs->r[1] += (uint32_t)(44);
    // 0x8c07f7e0: mov.w r0,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[0]));
    // 0x8c07f7e2: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07f7e4: mov.w @(r0,r15),r6
    regs->r[6] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07f7e6: extu.w r6,r6
    regs->r[6] = regs->r[6] & 0xffffu;
    // 0x8c07f7e8: mov #2,r5
    regs->r[5] = (uint32_t)(2);
    // 0x8c07f7ea: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07f7ec: mov.l 0x8c07f84c,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07f7ee: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c07f7f2u;
        // 0x8c07f7f0: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07f7f2:;
    // 0x8c07f7f2: mov.w 0x8c07f848,r2
    regs->r[2] = (uint32_t)(16128);
    // 0x8c07f7f4: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c07f7f6: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f7f8: add #42,r1
    regs->r[1] += (uint32_t)(42);
    // 0x8c07f7fa: mov.w r0,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[0]));
    // 0x8c07f7fc: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07f7fe: mov.w @(r0,r15),r6
    regs->r[6] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07f800: extu.w r6,r6
    regs->r[6] = regs->r[6] & 0xffffu;
    // 0x8c07f802: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07f804: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07f806: mov.l 0x8c07f84c,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07f808: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c07f80cu;
        // 0x8c07f80a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07f80c:;
    // 0x8c07f80c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f80e: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f810: add #44,r1
    regs->r[1] += (uint32_t)(44);
    // 0x8c07f812: mov.w @r1,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1]))));
    // 0x8c07f814: or r0,r2
    regs->r[2] |= regs->r[0];
    // 0x8c07f816: mov #44,r0
    regs->r[0] = (uint32_t)(44);
    // 0x8c07f818: mov.w r2,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07f81a: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07f81c: mov.w @(r0,r15),r6
    regs->r[6] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07f81e: extu.w r6,r6
    regs->r[6] = regs->r[6] & 0xffffu;
    // 0x8c07f820: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07f822: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07f824: mov.l 0x8c07f84c,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07f826: jsr @r3
    regs->cycles += 15;
    {
        regs->pr = 0x8c07f82au;
        // 0x8c07f828: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07f82a:;
    // 0x8c07f82a: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f82c: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f82e: add #42,r1
    regs->r[1] += (uint32_t)(42);
    // 0x8c07f830: mov.w @r1,r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1]))));
    // 0x8c07f832: or r0,r2
    regs->r[2] |= regs->r[0];
    // 0x8c07f834: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c07f836: mov.w r2,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07f838: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c07f83a: mov #36,r0
    regs->r[0] = (uint32_t)(36);
    // 0x8c07f83c: mov.w r3,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[3]));
    // 0x8c07f83e: bra 0x8c07fe30
    regs->cycles += 12;
    {
        // 0x8c07f840: nop (delay slot)
        goto L_8c07fe30;
    }
L_8c07f850:
    // block 0x8c07f850 fp mode pr=? sz=?
    // 0x8c07f850: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f852: mov.l 0x8c07f8c8,r3
    regs->r[3] = 0x00010000u;
    // 0x8c07f854: mov.l @(20,r2),r1
    regs->r[1] = hal_mem_read32(regs->r[2] + 20u);
    // 0x8c07f856: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c07f858: bt 0x8c07f868
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07f868; }
L_8c07f85a:
    // block 0x8c07f85a fp mode pr=? sz=?
    // 0x8c07f85a: mov #44,r0
    regs->r[0] = (uint32_t)(44);
    // 0x8c07f85c: mov.w @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07f85e: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c07f860: add #46,r2
    regs->r[2] += (uint32_t)(46);
    // 0x8c07f862: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    // 0x8c07f864: bra 0x8c07f870
    regs->cycles += 7;
    {
        // 0x8c07f866: nop (delay slot)
        goto L_8c07f870;
    }
L_8c07f868:
    // block 0x8c07f868 fp mode pr=? sz=?
    // 0x8c07f868: mov #42,r0
    regs->r[0] = (uint32_t)(42);
    // 0x8c07f86a: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07f86c: mov #46,r0
    regs->r[0] = (uint32_t)(46);
    // 0x8c07f86e: mov.w r2,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[2]));
    regs->cycles += 4;
L_8c07f870:
    // block 0x8c07f870 fp mode pr=? sz=?
    // 0x8c07f870: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f872: mov #18,r0
    regs->r[0] = (uint32_t)(18);
    // 0x8c07f874: mov.b @(r0,r3),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[3] + regs->r[0]))));
    // 0x8c07f876: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c07f878: bt 0x8c07f89a
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07f89a; }
L_8c07f87a:
    // block 0x8c07f87a fp mode pr=? sz=?
    // 0x8c07f87a: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c07f87c: mov.l @(28,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f87e: mov #18,r0
    regs->r[0] = (uint32_t)(18);
    // 0x8c07f880: mov.b @(r0,r5),r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[5] + regs->r[0]))));
    // 0x8c07f882: extu.b r5,r5
    regs->r[5] = regs->r[5] & 0xffu;
    // 0x8c07f884: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07f886: mov.l 0x8c07f8cc,r3
    regs->r[3] = 0x8c07e3ecu;
    // 0x8c07f888: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c07f88cu;
        // 0x8c07f88a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07e3ecu, regs);
        }
    }
L_8c07f88c:;
    // 0x8c07f88c: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c07f88e: bf 0x8c07f89a
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f89a; }
L_8c07f890:
    // block 0x8c07f890 fp mode pr=? sz=?
    // 0x8c07f890: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f892: add #24,r3
    regs->r[3] += (uint32_t)(24);
    // 0x8c07f894: mov.l r3,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[3]);
    // 0x8c07f896: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07f898: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07f89a:
    // block 0x8c07f89a fp mode pr=? sz=?
    // 0x8c07f89a: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f89c: mov.l @(20,r1),r3
    regs->r[3] = hal_mem_read32(regs->r[1] + 20u);
    // 0x8c07f89e: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c07f8a0: bf 0x8c07f8a6
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f8a6; }
L_8c07f8a2:
    // block 0x8c07f8a2 fp mode pr=? sz=?
    // 0x8c07f8a2: bra 0x8c07fb34
    regs->cycles += 2;
    {
        // 0x8c07f8a4: nop (delay slot)
        goto L_8c07fb34;
    }
L_8c07f8a6:
    // block 0x8c07f8a6 fp mode pr=? sz=?
    // 0x8c07f8a6: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f8a8: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07f8aa: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c07f8ac: bt 0x8c07f8d4
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07f8d4; }
L_8c07f8ae:
    // block 0x8c07f8ae fp mode pr=? sz=?
    // 0x8c07f8ae: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f8b0: mov.l 0x8c07f8d0,r3
    regs->r[3] = 0x8c0a4158u;
    // 0x8c07f8b2: jsr @r3
    regs->cycles += 4;
    {
        regs->pr = 0x8c07f8b6u;
        // 0x8c07f8b4: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a4158u, regs);
        }
    }
L_8c07f8b6:;
    // 0x8c07f8b6: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f8b8: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c07f8ba: bf 0x8c07f8d4
    regs->cycles += 3;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f8d4; }
L_8c07f8bc:
    // block 0x8c07f8bc fp mode pr=? sz=?
    // 0x8c07f8bc: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f8be: add #24,r3
    regs->r[3] += (uint32_t)(24);
    // 0x8c07f8c0: mov.l r3,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[3]);
    // 0x8c07f8c2: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07f8c4: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07f8d4:
    // block 0x8c07f8d4 fp mode pr=? sz=?
    // 0x8c07f8d4: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f8d6: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07f8d8: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c07f8da: bt 0x8c07f8f4
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07f8f4; }
L_8c07f8dc:
    // block 0x8c07f8dc fp mode pr=? sz=?
    // 0x8c07f8dc: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f8de: mov.l 0x8c07f94c,r3
    regs->r[3] = 0x8c0a4158u;
    // 0x8c07f8e0: jsr @r3
    regs->cycles += 4;
    {
        regs->pr = 0x8c07f8e4u;
        // 0x8c07f8e2: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a4158u, regs);
        }
    }
L_8c07f8e4:;
    // 0x8c07f8e4: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f8e6: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c07f8e8: bf 0x8c07f8f4
    regs->cycles += 3;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f8f4; }
L_8c07f8ea:
    // block 0x8c07f8ea fp mode pr=? sz=?
    // 0x8c07f8ea: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f8ec: add #24,r3
    regs->r[3] += (uint32_t)(24);
    // 0x8c07f8ee: mov.l r3,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[3]);
    // 0x8c07f8f0: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07f8f2: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07f8f4:
    // block 0x8c07f8f4 fp mode pr=? sz=?
    // 0x8c07f8f4: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f8f6: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07f8f8: tst #4,r0
    regs->t = (regs->r[0] & 4u) == 0;
    // 0x8c07f8fa: bt 0x8c07f91e
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07f91e; }
L_8c07f8fc:
    // block 0x8c07f8fc fp mode pr=? sz=?
    // 0x8c07f8fc: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c07f8fe: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f900: mov.l 0x8c07f950,r3
    regs->r[3] = 0x8c0a3d98u;
    // 0x8c07f902: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c07f906u;
        // 0x8c07f904: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3d98u, regs);
        }
    }
L_8c07f906:;
    // 0x8c07f906: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f908: add #19,r1
    regs->r[1] += (uint32_t)(19);
    // 0x8c07f90a: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c07f90c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f90e: mov.w 0x8c07f948,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c07f910: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c07f912: bf 0x8c07f91e
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f91e; }
L_8c07f914:
    // block 0x8c07f914 fp mode pr=? sz=?
    // 0x8c07f914: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f916: add #24,r1
    regs->r[1] += (uint32_t)(24);
    // 0x8c07f918: mov.l r1,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[1]);
    // 0x8c07f91a: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07f91c: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07f91e:
    // block 0x8c07f91e fp mode pr=? sz=?
    // 0x8c07f91e: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f920: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07f922: tst #8,r0
    regs->t = (regs->r[0] & 8u) == 0;
    // 0x8c07f924: bt 0x8c07f954
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07f954; }
L_8c07f926:
    // block 0x8c07f926 fp mode pr=? sz=?
    // 0x8c07f926: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07f928: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f92a: mov.l 0x8c07f950,r3
    regs->r[3] = 0x8c0a3d98u;
    // 0x8c07f92c: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c07f930u;
        // 0x8c07f92e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3d98u, regs);
        }
    }
L_8c07f930:;
    // 0x8c07f930: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f932: add #19,r1
    regs->r[1] += (uint32_t)(19);
    // 0x8c07f934: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c07f936: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f938: mov.w 0x8c07f948,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c07f93a: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c07f93c: bf 0x8c07f954
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f954; }
L_8c07f93e:
    // block 0x8c07f93e fp mode pr=? sz=?
    // 0x8c07f93e: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f940: add #24,r1
    regs->r[1] += (uint32_t)(24);
    // 0x8c07f942: mov.l r1,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[1]);
    // 0x8c07f944: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07f946: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07f954:
    // block 0x8c07f954 fp mode pr=? sz=?
    // 0x8c07f954: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f956: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07f958: tst #16,r0
    regs->t = (regs->r[0] & 16u) == 0;
    // 0x8c07f95a: bt 0x8c07f97e
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07f97e; }
L_8c07f95c:
    // block 0x8c07f95c fp mode pr=? sz=?
    // 0x8c07f95c: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c07f95e: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f960: mov.l 0x8c07f9d4,r3
    regs->r[3] = 0x8c0a3e64u;
    // 0x8c07f962: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c07f966u;
        // 0x8c07f964: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3e64u, regs);
        }
    }
L_8c07f966:;
    // 0x8c07f966: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f968: add #19,r1
    regs->r[1] += (uint32_t)(19);
    // 0x8c07f96a: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c07f96c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f96e: mov.w 0x8c07f9d2,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c07f970: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c07f972: bf 0x8c07f97e
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f97e; }
L_8c07f974:
    // block 0x8c07f974 fp mode pr=? sz=?
    // 0x8c07f974: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f976: add #24,r1
    regs->r[1] += (uint32_t)(24);
    // 0x8c07f978: mov.l r1,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[1]);
    // 0x8c07f97a: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07f97c: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07f97e:
    // block 0x8c07f97e fp mode pr=? sz=?
    // 0x8c07f97e: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f980: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07f982: tst #32,r0
    regs->t = (regs->r[0] & 32u) == 0;
    // 0x8c07f984: bt 0x8c07f9a8
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07f9a8; }
L_8c07f986:
    // block 0x8c07f986 fp mode pr=? sz=?
    // 0x8c07f986: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07f988: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f98a: mov.l 0x8c07f9d4,r3
    regs->r[3] = 0x8c0a3e64u;
    // 0x8c07f98c: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c07f990u;
        // 0x8c07f98e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3e64u, regs);
        }
    }
L_8c07f990:;
    // 0x8c07f990: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f992: add #19,r1
    regs->r[1] += (uint32_t)(19);
    // 0x8c07f994: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c07f996: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f998: mov.w 0x8c07f9d2,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c07f99a: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c07f99c: bf 0x8c07f9a8
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f9a8; }
L_8c07f99e:
    // block 0x8c07f99e fp mode pr=? sz=?
    // 0x8c07f99e: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f9a0: add #24,r1
    regs->r[1] += (uint32_t)(24);
    // 0x8c07f9a2: mov.l r1,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[1]);
    // 0x8c07f9a4: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07f9a6: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07f9a8:
    // block 0x8c07f9a8 fp mode pr=? sz=?
    // 0x8c07f9a8: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f9aa: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07f9ac: tst #64,r0
    regs->t = (regs->r[0] & 64u) == 0;
    // 0x8c07f9ae: bt 0x8c07f9dc
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07f9dc; }
L_8c07f9b0:
    // block 0x8c07f9b0 fp mode pr=? sz=?
    // 0x8c07f9b0: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c07f9b2: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f9b4: mov.l 0x8c07f9d8,r3
    regs->r[3] = 0x8c0a3f50u;
    // 0x8c07f9b6: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c07f9bau;
        // 0x8c07f9b8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3f50u, regs);
        }
    }
L_8c07f9ba:;
    // 0x8c07f9ba: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f9bc: add #19,r1
    regs->r[1] += (uint32_t)(19);
    // 0x8c07f9be: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c07f9c0: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f9c2: mov.w 0x8c07f9d2,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c07f9c4: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c07f9c6: bf 0x8c07f9dc
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c07f9dc; }
L_8c07f9c8:
    // block 0x8c07f9c8 fp mode pr=? sz=?
    // 0x8c07f9c8: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f9ca: add #24,r1
    regs->r[1] += (uint32_t)(24);
    // 0x8c07f9cc: mov.l r1,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[1]);
    // 0x8c07f9ce: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07f9d0: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07f9dc:
    // block 0x8c07f9dc fp mode pr=? sz=?
    // 0x8c07f9dc: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f9de: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07f9e0: tst #128,r0
    regs->t = (regs->r[0] & 128u) == 0;
    // 0x8c07f9e2: bt 0x8c07fa06
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07fa06; }
L_8c07f9e4:
    // block 0x8c07f9e4 fp mode pr=? sz=?
    // 0x8c07f9e4: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07f9e6: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07f9e8: mov.l 0x8c07fa64,r3
    regs->r[3] = 0x8c0a3f50u;
    // 0x8c07f9ea: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c07f9eeu;
        // 0x8c07f9ec: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3f50u, regs);
        }
    }
L_8c07f9ee:;
    // 0x8c07f9ee: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07f9f0: add #19,r1
    regs->r[1] += (uint32_t)(19);
    // 0x8c07f9f2: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c07f9f4: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07f9f6: mov.w 0x8c07fa5e,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c07f9f8: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c07f9fa: bf 0x8c07fa06
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c07fa06; }
L_8c07f9fc:
    // block 0x8c07f9fc fp mode pr=? sz=?
    // 0x8c07f9fc: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07f9fe: add #24,r1
    regs->r[1] += (uint32_t)(24);
    // 0x8c07fa00: mov.l r1,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[1]);
    // 0x8c07fa02: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07fa04: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07fa06:
    // block 0x8c07fa06 fp mode pr=? sz=?
    // 0x8c07fa06: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fa08: mov.w 0x8c07fa60,r3
    regs->r[3] = (uint32_t)(256);
    // 0x8c07fa0a: mov.l @(20,r2),r1
    regs->r[1] = hal_mem_read32(regs->r[2] + 20u);
    // 0x8c07fa0c: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c07fa0e: bt 0x8c07fa32
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fa32; }
L_8c07fa10:
    // block 0x8c07fa10 fp mode pr=? sz=?
    // 0x8c07fa10: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c07fa12: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fa14: mov.l 0x8c07fa68,r2
    regs->r[2] = 0x8c0a4070u;
    // 0x8c07fa16: jsr @r2
    regs->cycles += 5;
    {
        regs->pr = 0x8c07fa1au;
        // 0x8c07fa18: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a4070u, regs);
        }
    }
L_8c07fa1a:;
    // 0x8c07fa1a: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07fa1c: add #19,r1
    regs->r[1] += (uint32_t)(19);
    // 0x8c07fa1e: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c07fa20: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07fa22: mov.w 0x8c07fa5e,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c07fa24: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c07fa26: bf 0x8c07fa32
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c07fa32; }
L_8c07fa28:
    // block 0x8c07fa28 fp mode pr=? sz=?
    // 0x8c07fa28: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fa2a: add #24,r1
    regs->r[1] += (uint32_t)(24);
    // 0x8c07fa2c: mov.l r1,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[1]);
    // 0x8c07fa2e: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07fa30: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07fa32:
    // block 0x8c07fa32 fp mode pr=? sz=?
    // 0x8c07fa32: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fa34: mov.w 0x8c07fa62,r3
    regs->r[3] = (uint32_t)(512);
    // 0x8c07fa36: mov.l @(20,r2),r1
    regs->r[1] = hal_mem_read32(regs->r[2] + 20u);
    // 0x8c07fa38: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c07fa3a: bt 0x8c07fa6c
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fa6c; }
L_8c07fa3c:
    // block 0x8c07fa3c fp mode pr=? sz=?
    // 0x8c07fa3c: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07fa3e: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fa40: mov.l 0x8c07fa68,r2
    regs->r[2] = 0x8c0a4070u;
    // 0x8c07fa42: jsr @r2
    regs->cycles += 5;
    {
        regs->pr = 0x8c07fa46u;
        // 0x8c07fa44: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a4070u, regs);
        }
    }
L_8c07fa46:;
    // 0x8c07fa46: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07fa48: add #19,r1
    regs->r[1] += (uint32_t)(19);
    // 0x8c07fa4a: mov.b r0,@r1
    hal_mem_write8(regs->r[1], (uint8_t)(regs->r[0]));
    // 0x8c07fa4c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07fa4e: mov.w 0x8c07fa5e,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c07fa50: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c07fa52: bf 0x8c07fa6c
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c07fa6c; }
L_8c07fa54:
    // block 0x8c07fa54 fp mode pr=? sz=?
    // 0x8c07fa54: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fa56: add #24,r1
    regs->r[1] += (uint32_t)(24);
    // 0x8c07fa58: mov.l r1,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[1]);
    // 0x8c07fa5a: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07fa5c: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07fa6c:
    // block 0x8c07fa6c fp mode pr=? sz=?
    // 0x8c07fa6c: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fa6e: mov.w 0x8c07fada,r3
    regs->r[3] = (uint32_t)(1024);
    // 0x8c07fa70: mov.l @(20,r2),r1
    regs->r[1] = hal_mem_read32(regs->r[2] + 20u);
    // 0x8c07fa72: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c07fa74: bt 0x8c07fa92
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fa92; }
L_8c07fa76:
    // block 0x8c07fa76 fp mode pr=? sz=?
    // 0x8c07fa76: mov.l @(28,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fa78: mov.w @(2,r5),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[5] + 2u))));
    // 0x8c07fa7a: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c07fa7c: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fa7e: bsr 0x8c07ff10
    regs->cycles += 6;
    {
        regs->pr = 0x8c07fa82u;
        // 0x8c07fa80: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07ff10u, regs);
        }
    }
L_8c07fa82:;
    // 0x8c07fa82: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07fa84: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c07fa86: bt 0x8c07fa92
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c07fa92; }
L_8c07fa88:
    // block 0x8c07fa88 fp mode pr=? sz=?
    // 0x8c07fa88: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fa8a: add #24,r2
    regs->r[2] += (uint32_t)(24);
    // 0x8c07fa8c: mov.l r2,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[2]);
    // 0x8c07fa8e: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07fa90: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07fa92:
    // block 0x8c07fa92 fp mode pr=? sz=?
    // 0x8c07fa92: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fa94: mov.w 0x8c07fadc,r3
    regs->r[3] = (uint32_t)(2048);
    // 0x8c07fa96: mov.l @(20,r1),r2
    regs->r[2] = hal_mem_read32(regs->r[1] + 20u);
    // 0x8c07fa98: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c07fa9a: bt 0x8c07fab8
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fab8; }
L_8c07fa9c:
    // block 0x8c07fa9c fp mode pr=? sz=?
    // 0x8c07fa9c: mov.l @(28,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fa9e: mov.w @(2,r5),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[5] + 2u))));
    // 0x8c07faa0: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c07faa2: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07faa4: bsr 0x8c07ff10
    regs->cycles += 6;
    {
        regs->pr = 0x8c07faa8u;
        // 0x8c07faa6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07ff10u, regs);
        }
    }
L_8c07faa8:;
    // 0x8c07faa8: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07faaa: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c07faac: bt 0x8c07fab8
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c07fab8; }
L_8c07faae:
    // block 0x8c07faae fp mode pr=? sz=?
    // 0x8c07faae: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fab0: add #24,r2
    regs->r[2] += (uint32_t)(24);
    // 0x8c07fab2: mov.l r2,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[2]);
    // 0x8c07fab4: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07fab6: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07fab8:
    // block 0x8c07fab8 fp mode pr=? sz=?
    // 0x8c07fab8: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07faba: mov.w 0x8c07fade,r3
    regs->r[3] = (uint32_t)(8192);
    // 0x8c07fabc: mov.l @(20,r1),r2
    regs->r[2] = hal_mem_read32(regs->r[1] + 20u);
    // 0x8c07fabe: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c07fac0: bt 0x8c07fae4
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fae4; }
L_8c07fac2:
    // block 0x8c07fac2 fp mode pr=? sz=?
    // 0x8c07fac2: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c07fac4: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fac6: mov.l 0x8c07fae0,r2
    regs->r[2] = 0x8c0a41a2u;
    // 0x8c07fac8: jsr @r2
    regs->cycles += 5;
    {
        regs->pr = 0x8c07faccu;
        // 0x8c07faca: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a41a2u, regs);
        }
    }
L_8c07facc:;
    // 0x8c07facc: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c07face: bf 0x8c07fae4
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c07fae4; }
L_8c07fad0:
    // block 0x8c07fad0 fp mode pr=? sz=?
    // 0x8c07fad0: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fad2: add #24,r2
    regs->r[2] += (uint32_t)(24);
    // 0x8c07fad4: mov.l r2,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[2]);
    // 0x8c07fad6: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07fad8: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07fae4:
    // block 0x8c07fae4 fp mode pr=? sz=?
    // 0x8c07fae4: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fae6: mov.w 0x8c07fb28,r3
    regs->r[3] = (uint32_t)(16384);
    // 0x8c07fae8: mov.l @(20,r1),r2
    regs->r[2] = hal_mem_read32(regs->r[1] + 20u);
    // 0x8c07faea: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c07faec: bt 0x8c07fb06
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fb06; }
L_8c07faee:
    // block 0x8c07faee fp mode pr=? sz=?
    // 0x8c07faee: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c07faf0: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07faf2: mov.l 0x8c07fb2c,r2
    regs->r[2] = 0x8c0a41a2u;
    // 0x8c07faf4: jsr @r2
    regs->cycles += 5;
    {
        regs->pr = 0x8c07faf8u;
        // 0x8c07faf6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a41a2u, regs);
        }
    }
L_8c07faf8:;
    // 0x8c07faf8: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c07fafa: bf 0x8c07fb06
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c07fb06; }
L_8c07fafc:
    // block 0x8c07fafc fp mode pr=? sz=?
    // 0x8c07fafc: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fafe: add #24,r2
    regs->r[2] += (uint32_t)(24);
    // 0x8c07fb00: mov.l r2,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[2]);
    // 0x8c07fb02: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07fb04: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07fb06:
    // block 0x8c07fb06 fp mode pr=? sz=?
    // 0x8c07fb06: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fb08: mov.l 0x8c07fb30,r3
    regs->r[3] = 0x00008000u;
    // 0x8c07fb0a: mov.l @(20,r1),r2
    regs->r[2] = hal_mem_read32(regs->r[1] + 20u);
    // 0x8c07fb0c: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c07fb0e: bt 0x8c07fb34
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fb34; }
L_8c07fb10:
    // block 0x8c07fb10 fp mode pr=? sz=?
    // 0x8c07fb10: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c07fb12: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fb14: mov.l 0x8c07fb2c,r2
    regs->r[2] = 0x8c0a41a2u;
    // 0x8c07fb16: jsr @r2
    regs->cycles += 5;
    {
        regs->pr = 0x8c07fb1au;
        // 0x8c07fb18: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a41a2u, regs);
        }
    }
L_8c07fb1a:;
    // 0x8c07fb1a: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c07fb1c: bf 0x8c07fb34
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c07fb34; }
L_8c07fb1e:
    // block 0x8c07fb1e fp mode pr=? sz=?
    // 0x8c07fb1e: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fb20: add #24,r2
    regs->r[2] += (uint32_t)(24);
    // 0x8c07fb22: mov.l r2,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[2]);
    // 0x8c07fb24: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07fb26: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07fb34:
    // block 0x8c07fb34 fp mode pr=? sz=?
    // 0x8c07fb34: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c07fb36: mov.l @(12,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07fb38: mov.l 0x8c07fbd4,r3
    regs->r[3] = 0x8c0a5a50u;
    // 0x8c07fb3a: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c07fb3eu;
        // 0x8c07fb3c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a5a50u, regs);
        }
    }
L_8c07fb3e:;
    // 0x8c07fb3e: mov.w r0,@(20,r15)
    hal_mem_write16(regs->r[15] + 20u, (uint16_t)(regs->r[0]));
    // 0x8c07fb40: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07fb42: mov.l @(12,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c07fb44: mov.l 0x8c07fbd4,r3
    regs->r[3] = 0x8c0a5a50u;
    // 0x8c07fb46: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c07fb4au;
        // 0x8c07fb48: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a5a50u, regs);
        }
    }
L_8c07fb4a:;
    // 0x8c07fb4a: mov.w r0,@(22,r15)
    hal_mem_write16(regs->r[15] + 22u, (uint16_t)(regs->r[0]));
    // 0x8c07fb4c: mov.w @(20,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 20u))));
    // 0x8c07fb4e: mov r0,r2
    regs->r[2] = regs->r[0];
    // 0x8c07fb50: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fb52: mov.w @(10,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 10u))));
    // 0x8c07fb54: cmp/ge r0,r2
    regs->t = (int32_t)(regs->r[2]) >= (int32_t)(regs->r[0]);
    // 0x8c07fb56: bt 0x8c07fb5c
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c07fb5c; }
L_8c07fb58:
    // block 0x8c07fb58 fp mode pr=? sz=?
    // 0x8c07fb58: bra 0x8c07fe20
    regs->cycles += 2;
    {
        // 0x8c07fb5a: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fb5c:
    // block 0x8c07fb5c fp mode pr=? sz=?
    // 0x8c07fb5c: mov.w @(22,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 22u))));
    // 0x8c07fb5e: mov r0,r2
    regs->r[2] = regs->r[0];
    // 0x8c07fb60: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fb62: mov.w @(14,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 14u))));
    // 0x8c07fb64: cmp/ge r0,r2
    regs->t = (int32_t)(regs->r[2]) >= (int32_t)(regs->r[0]);
    // 0x8c07fb66: bt 0x8c07fb6c
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c07fb6c; }
L_8c07fb68:
    // block 0x8c07fb68 fp mode pr=? sz=?
    // 0x8c07fb68: bra 0x8c07fe20
    regs->cycles += 2;
    {
        // 0x8c07fb6a: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fb6c:
    // block 0x8c07fb6c fp mode pr=? sz=?
    // 0x8c07fb6c: mov #46,r0
    regs->r[0] = (uint32_t)(46);
    // 0x8c07fb6e: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07fb70: extu.w r2,r2
    regs->r[2] = regs->r[2] & 0xffffu;
    // 0x8c07fb72: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fb74: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c07fb76: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07fb78: and r0,r2
    regs->r[2] &= regs->r[0];
    // 0x8c07fb7a: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fb7c: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c07fb7e: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07fb80: cmp/eq r0,r2
    regs->t = regs->r[2] == regs->r[0];
    // 0x8c07fb82: bt 0x8c07fb88
    regs->cycles += 12;
    if (regs->t) { regs->cycles += 1; goto L_8c07fb88; }
L_8c07fb84:
    // block 0x8c07fb84 fp mode pr=? sz=?
    // 0x8c07fb84: bra 0x8c07fe20
    regs->cycles += 2;
    {
        // 0x8c07fb86: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fb88:
    // block 0x8c07fb88 fp mode pr=? sz=?
    // 0x8c07fb88: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fb8a: mov.w @(2,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 2u))));
    // 0x8c07fb8c: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c07fb8e: bt 0x8c07fbdc
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07fbdc; }
L_8c07fb90:
    // block 0x8c07fb90 fp mode pr=? sz=?
    // 0x8c07fb90: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07fb92: mov.w @(r0,r15),r6
    regs->r[6] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07fb94: extu.w r6,r6
    regs->r[6] = regs->r[6] & 0xffffu;
    // 0x8c07fb96: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c07fb98: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07fb9a: mov.l 0x8c07fbd8,r3
    regs->r[3] = 0x8c07a920u;
    // 0x8c07fb9c: jsr @r3
    regs->cycles += 8;
    {
        regs->pr = 0x8c07fba0u;
        // 0x8c07fb9e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a920u, regs);
        }
    }
L_8c07fba0:;
    // 0x8c07fba0: mov.w 0x8c07fbd2,r2
    regs->r[2] = (uint32_t)(16128);
    // 0x8c07fba2: and r2,r0
    regs->r[0] &= regs->r[2];
    // 0x8c07fba4: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07fba6: add #40,r1
    regs->r[1] += (uint32_t)(40);
    // 0x8c07fba8: mov.w r0,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[0]));
    // 0x8c07fbaa: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fbac: mov #4,r2
    regs->r[2] = (uint32_t)(4);
    // 0x8c07fbae: mov.w @(r0,r2),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + regs->r[0]))));
    // 0x8c07fbb0: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fbb2: mov.w @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 2u))));
    // 0x8c07fbb4: or r2,r0
    regs->r[0] |= regs->r[2];
    // 0x8c07fbb6: mov.w r0,@(26,r15)
    hal_mem_write16(regs->r[15] + 26u, (uint16_t)(regs->r[0]));
    // 0x8c07fbb8: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07fbba: not r0,r0
    regs->r[0] = ~regs->r[0];
    // 0x8c07fbbc: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c07fbbe: add #40,r1
    regs->r[1] += (uint32_t)(40);
    // 0x8c07fbc0: mov.w @r1,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1]))));
    // 0x8c07fbc2: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c07fbc4: tst r3,r0
    regs->t = (regs->r[0] & regs->r[3]) == 0;
    // 0x8c07fbc6: bt 0x8c07fbdc
    regs->cycles += 20;
    if (regs->t) { regs->cycles += 1; goto L_8c07fbdc; }
L_8c07fbc8:
    // block 0x8c07fbc8 fp mode pr=? sz=?
    // 0x8c07fbc8: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fbca: add #24,r2
    regs->r[2] += (uint32_t)(24);
    // 0x8c07fbcc: mov.l r2,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[2]);
    // 0x8c07fbce: bra 0x8c07fe26
    regs->cycles += 5;
    {
        // 0x8c07fbd0: nop (delay slot)
        goto L_8c07fe26;
    }
L_8c07fbdc:
    // block 0x8c07fbdc fp mode pr=? sz=?
    // 0x8c07fbdc: mov.l @(28,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fbde: mov.l 0x8c07fbf0,r3
    regs->r[3] = 0x00040000u;
    // 0x8c07fbe0: mov.l @(20,r1),r2
    regs->r[2] = hal_mem_read32(regs->r[1] + 20u);
    // 0x8c07fbe2: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c07fbe4: bt 0x8c07fbf4
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fbf4; }
L_8c07fbe6:
    // block 0x8c07fbe6 fp mode pr=? sz=?
    // 0x8c07fbe6: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c07fbe8: mov.l r0,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[0]);
    // 0x8c07fbea: bra 0x8c07fc02
    regs->cycles += 4;
    {
        // 0x8c07fbec: nop (delay slot)
        goto L_8c07fc02;
    }
L_8c07fbf4:
    // block 0x8c07fbf4 fp mode pr=? sz=?
    // 0x8c07fbf4: mov.l @(28,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fbf6: mov.w @r5,r5
    regs->r[5] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[5]))));
    // 0x8c07fbf8: mov.l @(60,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fbfa: bsr 0x8c07f6c0
    regs->cycles += 5;
    {
        regs->pr = 0x8c07fbfeu;
        // 0x8c07fbfc: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f6c0u, regs);
        }
    }
L_8c07fbfe:;
    // 0x8c07fbfe: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c07fc00: mov.l r0,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[0]);
    regs->cycles += 2;
L_8c07fc02:
    // block 0x8c07fc02 fp mode pr=? sz=?
    // 0x8c07fc02: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c07fc04: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c07fc06: bf 0x8c07fc0c
    regs->cycles += 3;
    if (!regs->t) { regs->cycles += 1; goto L_8c07fc0c; }
L_8c07fc08:
    // block 0x8c07fc08 fp mode pr=? sz=?
    // 0x8c07fc08: bra 0x8c07fe20
    regs->cycles += 2;
    {
        // 0x8c07fc0a: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fc0c:
    // block 0x8c07fc0c fp mode pr=? sz=?
    // 0x8c07fc0c: mov.l @(28,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fc0e: mov.b @(8,r5),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[5] + 8u))));
    // 0x8c07fc10: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c07fc12: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c07fc14: mov.l 0x8c07fca4,r3
    regs->r[3] = 0x8c07a210u;
    // 0x8c07fc16: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c07fc1au;
        // 0x8c07fc18: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a210u, regs);
        }
    }
L_8c07fc1a:;
    // 0x8c07fc1a: mov.l @(60,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fc1c: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fc1e: mov.w @(12,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + 12u))));
    // 0x8c07fc20: mov.w 0x8c07fc94,r1
    regs->r[1] = (uint32_t)(1242);
    // 0x8c07fc22: add r2,r1
    regs->r[1] += regs->r[2];
    // 0x8c07fc24: mov.w @r1,r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1]))));
    // 0x8c07fc26: sub r0,r1
    regs->r[1] -= regs->r[0];
    // 0x8c07fc28: mov.w 0x8c07fc94,r0
    regs->r[0] = (uint32_t)(1242);
    // 0x8c07fc2a: mov.w r1,@(r0,r2)
    hal_mem_write16(regs->r[2] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c07fc2c: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fc2e: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fc30: mov.w @(16,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2] + 16u))));
    // 0x8c07fc32: mov.w 0x8c07fc96,r1
    regs->r[1] = (uint32_t)(1248);
    // 0x8c07fc34: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c07fc36: mov.w @r1,r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[1]))));
    // 0x8c07fc38: sub r0,r1
    regs->r[1] -= regs->r[0];
    // 0x8c07fc3a: mov.w 0x8c07fc96,r0
    regs->r[0] = (uint32_t)(1248);
    // 0x8c07fc3c: mov.w r1,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c07fc3e: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fc40: mov.w 0x8c07fc98,r2
    regs->r[2] = (uint32_t)(4096);
    // 0x8c07fc42: mov.l @(20,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + 20u);
    // 0x8c07fc44: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c07fc46: bt 0x8c07fc60
    regs->cycles += 23;
    if (regs->t) { regs->cycles += 1; goto L_8c07fc60; }
L_8c07fc48:
    // block 0x8c07fc48 fp mode pr=? sz=?
    // 0x8c07fc48: mov.l @(60,r15),r6
    regs->r[6] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fc4a: mov.w 0x8c07fc9a,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c07fc4c: mov.w @(r0,r6),r6
    regs->r[6] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[6] + regs->r[0]))));
    // 0x8c07fc4e: mov.l @(60,r15),r5
    regs->r[5] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fc50: mov.w 0x8c07fc9c,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c07fc52: mov.l @(r0,r5),r5
    regs->r[5] = hal_mem_read32(regs->r[5] + regs->r[0]);
    // 0x8c07fc54: mov #1,r4
    regs->r[4] = (uint32_t)(1);
    // 0x8c07fc56: mov.l 0x8c07fca8,r3
    regs->r[3] = 0x8c0bd39eu;
    // 0x8c07fc58: jsr @r3
    regs->cycles += 10;
    {
        regs->pr = 0x8c07fc5cu;
        // 0x8c07fc5a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0bd39eu, regs);
        }
    }
L_8c07fc5c:;
    // 0x8c07fc5c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c07fc5e: mov.w r0,@(16,r15)
    hal_mem_write16(regs->r[15] + 16u, (uint16_t)(regs->r[0]));
    regs->cycles += 2;
L_8c07fc60:
    // block 0x8c07fc60 fp mode pr=? sz=?
    // 0x8c07fc60: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c07fc62: shll16 r3
    regs->r[3] <<= 16;
    // 0x8c07fc64: mov.l @(28,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fc66: mov.w @r2,r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[2]))));
    // 0x8c07fc68: extu.w r1,r1
    regs->r[1] = regs->r[1] & 0xffffu;
    // 0x8c07fc6a: mov.w @(16,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 16u))));
    // 0x8c07fc6c: add r0,r1
    regs->r[1] += regs->r[0];
    // 0x8c07fc6e: or r1,r3
    regs->r[3] |= regs->r[1];
    // 0x8c07fc70: mov.l r3,@r15
    hal_mem_write32(regs->r[15], regs->r[3]);
    // 0x8c07fc72: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fc74: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07fc76: tst #3,r0
    regs->t = (regs->r[0] & 3u) == 0;
    // 0x8c07fc78: bt 0x8c07fcc6
    regs->cycles += 13;
    if (regs->t) { regs->cycles += 1; goto L_8c07fcc6; }
L_8c07fc7a:
    // block 0x8c07fc7a fp mode pr=? sz=?
    // 0x8c07fc7a: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fc7c: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07fc7e: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c07fc80: bt 0x8c07fc90
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07fc90; }
L_8c07fc82:
    // block 0x8c07fc82 fp mode pr=? sz=?
    // 0x8c07fc82: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fc84: mov.w 0x8c07fc9e,r2
    regs->r[2] = (uint32_t)(1024);
    // 0x8c07fc86: mov.w 0x8c07fca0,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c07fc88: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07fc8a: or r2,r1
    regs->r[1] |= regs->r[2];
    // 0x8c07fc8c: mov.w 0x8c07fca0,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c07fc8e: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 7;
L_8c07fc90:
    // block 0x8c07fc90 fp mode pr=? sz=?
    // 0x8c07fc90: bra 0x8c07fcac
    regs->cycles += 2;
    {
        // 0x8c07fc92: nop (delay slot)
        goto L_8c07fcac;
    }
L_8c07fcac:
    // block 0x8c07fcac fp mode pr=? sz=?
    // 0x8c07fcac: mov.l @(28,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fcae: mov.l @(20,r0),r0
    regs->r[0] = hal_mem_read32(regs->r[0] + 20u);
    // 0x8c07fcb0: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c07fcb2: bt 0x8c07fcc2
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c07fcc2; }
L_8c07fcb4:
    // block 0x8c07fcb4 fp mode pr=? sz=?
    // 0x8c07fcb4: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fcb6: mov.w 0x8c07fd40,r2
    regs->r[2] = (uint32_t)(2048);
    // 0x8c07fcb8: mov.w 0x8c07fd42,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c07fcba: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07fcbc: or r2,r1
    regs->r[1] |= regs->r[2];
    // 0x8c07fcbe: mov.w 0x8c07fd42,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c07fcc0: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 7;
L_8c07fcc2:
    // block 0x8c07fcc2 fp mode pr=? sz=?
    // 0x8c07fcc2: bra 0x8c07fe20
    regs->cycles += 2;
    {
        // 0x8c07fcc4: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fcc6:
    // block 0x8c07fcc6 fp mode pr=? sz=?
    // 0x8c07fcc6: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fcc8: mov.w 0x8c07fd44,r2
    regs->r[2] = (uint32_t)(8192);
    // 0x8c07fcca: mov.l @(20,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + 20u);
    // 0x8c07fccc: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c07fcce: bt 0x8c07fd06
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fd06; }
L_8c07fcd0:
    // block 0x8c07fcd0 fp mode pr=? sz=?
    // 0x8c07fcd0: mov.l @(60,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fcd2: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fcd4: mov.w 0x8c07fd46,r1
    regs->r[1] = (uint32_t)(1405);
    // 0x8c07fcd6: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c07fcd8: mov.b @r1,r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1]))));
    // 0x8c07fcda: add #3,r3
    regs->r[3] += (uint32_t)(3);
    // 0x8c07fcdc: mov.w 0x8c07fd48,r1
    regs->r[1] = (uint32_t)(922);
    // 0x8c07fcde: add r0,r1
    regs->r[1] += regs->r[0];
    // 0x8c07fce0: mov.w r3,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[3]));
    // 0x8c07fce2: mov.l @(60,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fce4: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fce6: mov.w 0x8c07fd46,r1
    regs->r[1] = (uint32_t)(1405);
    // 0x8c07fce8: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c07fcea: mov.b @r1,r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1]))));
    // 0x8c07fcec: add #3,r3
    regs->r[3] += (uint32_t)(3);
    // 0x8c07fcee: mov.w 0x8c07fd4a,r1
    regs->r[1] = (uint32_t)(924);
    // 0x8c07fcf0: add r0,r1
    regs->r[1] += regs->r[0];
    // 0x8c07fcf2: mov.w r3,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[3]));
    // 0x8c07fcf4: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fcf6: mov.w 0x8c07fd4c,r0
    regs->r[0] = (uint32_t)(1184);
    // 0x8c07fcf8: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07fcfa: or #1,r0
    regs->r[0] |= 1u;
    // 0x8c07fcfc: mov.w 0x8c07fd4c,r1
    regs->r[1] = (uint32_t)(1184);
    // 0x8c07fcfe: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c07fd00: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c07fd02: bra 0x8c07fe20
    regs->cycles += 27;
    {
        // 0x8c07fd04: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fd06:
    // block 0x8c07fd06 fp mode pr=? sz=?
    // 0x8c07fd06: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fd08: mov.w 0x8c07fd4e,r1
    regs->r[1] = (uint32_t)(16384);
    // 0x8c07fd0a: mov.l @(20,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + 20u);
    // 0x8c07fd0c: tst r1,r3
    regs->t = (regs->r[3] & regs->r[1]) == 0;
    // 0x8c07fd0e: bt 0x8c07fd50
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fd50; }
L_8c07fd10:
    // block 0x8c07fd10 fp mode pr=? sz=?
    // 0x8c07fd10: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd12: mov.l @(60,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd14: mov.w 0x8c07fd46,r2
    regs->r[2] = (uint32_t)(1405);
    // 0x8c07fd16: mov.b @(r0,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c07fd18: add #3,r0
    regs->r[0] += (uint32_t)(3);
    // 0x8c07fd1a: mov.w 0x8c07fd48,r1
    regs->r[1] = (uint32_t)(922);
    // 0x8c07fd1c: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c07fd1e: mov.w r0,@r1
    hal_mem_write16(regs->r[1], (uint16_t)(regs->r[0]));
    // 0x8c07fd20: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd22: mov.l @(60,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd24: mov.w 0x8c07fd46,r0
    regs->r[0] = (uint32_t)(1405);
    // 0x8c07fd26: mov.b @(r0,r1),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c07fd28: add #3,r1
    regs->r[1] += (uint32_t)(3);
    // 0x8c07fd2a: mov.w 0x8c07fd4a,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c07fd2c: mov.w r1,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c07fd2e: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd30: mov.w 0x8c07fd4c,r0
    regs->r[0] = (uint32_t)(1184);
    // 0x8c07fd32: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07fd34: or #2,r0
    regs->r[0] |= 2u;
    // 0x8c07fd36: mov.w 0x8c07fd4c,r1
    regs->r[1] = (uint32_t)(1184);
    // 0x8c07fd38: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c07fd3a: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c07fd3c: bra 0x8c07fe20
    regs->cycles += 24;
    {
        // 0x8c07fd3e: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fd50:
    // block 0x8c07fd50 fp mode pr=? sz=?
    // 0x8c07fd50: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fd52: mov.l 0x8c07fe08,r0
    regs->r[0] = 0x00008000u;
    // 0x8c07fd54: mov.l @(20,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + 20u);
    // 0x8c07fd56: tst r0,r3
    regs->t = (regs->r[3] & regs->r[0]) == 0;
    // 0x8c07fd58: bt 0x8c07fd88
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fd88; }
L_8c07fd5a:
    // block 0x8c07fd5a fp mode pr=? sz=?
    // 0x8c07fd5a: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd5c: mov.l @(60,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd5e: mov.w 0x8c07fdfa,r0
    regs->r[0] = (uint32_t)(1405);
    // 0x8c07fd60: mov.b @(r0,r2),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c07fd62: add #3,r2
    regs->r[2] += (uint32_t)(3);
    // 0x8c07fd64: mov.w 0x8c07fdfc,r0
    regs->r[0] = (uint32_t)(922);
    // 0x8c07fd66: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07fd68: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd6a: mov.l @(60,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd6c: mov.w 0x8c07fdfa,r0
    regs->r[0] = (uint32_t)(1405);
    // 0x8c07fd6e: mov.b @(r0,r2),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c07fd70: add #3,r2
    regs->r[2] += (uint32_t)(3);
    // 0x8c07fd72: mov.w 0x8c07fdfe,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c07fd74: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07fd76: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd78: mov.w 0x8c07fe00,r0
    regs->r[0] = (uint32_t)(1184);
    // 0x8c07fd7a: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07fd7c: or #4,r0
    regs->r[0] |= 4u;
    // 0x8c07fd7e: mov.w 0x8c07fe00,r2
    regs->r[2] = (uint32_t)(1184);
    // 0x8c07fd80: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c07fd82: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    // 0x8c07fd84: bra 0x8c07fe20
    regs->cycles += 23;
    {
        // 0x8c07fd86: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fd88:
    // block 0x8c07fd88 fp mode pr=? sz=?
    // 0x8c07fd88: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fd8a: mov.w 0x8c07fe02,r2
    regs->r[2] = (uint32_t)(256);
    // 0x8c07fd8c: mov.l @(20,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + 20u);
    // 0x8c07fd8e: tst r2,r3
    regs->t = (regs->r[3] & regs->r[2]) == 0;
    // 0x8c07fd90: bt 0x8c07fdc2
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fdc2; }
L_8c07fd92:
    // block 0x8c07fd92 fp mode pr=? sz=?
    // 0x8c07fd92: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd94: mov.l @(60,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fd96: mov.w 0x8c07fdfa,r1
    regs->r[1] = (uint32_t)(1405);
    // 0x8c07fd98: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c07fd9a: add #3,r0
    regs->r[0] += (uint32_t)(3);
    // 0x8c07fd9c: mov.w 0x8c07fdfc,r2
    regs->r[2] = (uint32_t)(922);
    // 0x8c07fd9e: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c07fda0: mov.w r0,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[0]));
    // 0x8c07fda2: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fda4: mov.l @(60,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fda6: mov.w 0x8c07fdfa,r0
    regs->r[0] = (uint32_t)(1405);
    // 0x8c07fda8: mov.b @(r0,r2),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c07fdaa: add #3,r2
    regs->r[2] += (uint32_t)(3);
    // 0x8c07fdac: mov.w 0x8c07fdfe,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c07fdae: mov.w r2,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[2]));
    // 0x8c07fdb0: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fdb2: mov.w 0x8c07fe00,r0
    regs->r[0] = (uint32_t)(1184);
    // 0x8c07fdb4: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07fdb6: or #8,r0
    regs->r[0] |= 8u;
    // 0x8c07fdb8: mov.w 0x8c07fe00,r2
    regs->r[2] = (uint32_t)(1184);
    // 0x8c07fdba: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c07fdbc: mov.l r0,@r2
    hal_mem_write32(regs->r[2], regs->r[0]);
    // 0x8c07fdbe: bra 0x8c07fe20
    regs->cycles += 24;
    {
        // 0x8c07fdc0: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fdc2:
    // block 0x8c07fdc2 fp mode pr=? sz=?
    // 0x8c07fdc2: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fdc4: mov.w 0x8c07fe04,r0
    regs->r[0] = (uint32_t)(512);
    // 0x8c07fdc6: mov.l @(20,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + 20u);
    // 0x8c07fdc8: tst r0,r3
    regs->t = (regs->r[3] & regs->r[0]) == 0;
    // 0x8c07fdca: bt 0x8c07fe0c
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c07fe0c; }
L_8c07fdcc:
    // block 0x8c07fdcc fp mode pr=? sz=?
    // 0x8c07fdcc: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fdce: mov.l @(60,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fdd0: mov.w 0x8c07fdfa,r0
    regs->r[0] = (uint32_t)(1405);
    // 0x8c07fdd2: mov.b @(r0,r1),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c07fdd4: add #3,r1
    regs->r[1] += (uint32_t)(3);
    // 0x8c07fdd6: mov.w 0x8c07fdfc,r0
    regs->r[0] = (uint32_t)(922);
    // 0x8c07fdd8: mov.w r1,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c07fdda: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fddc: mov.l @(60,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fdde: mov.w 0x8c07fdfa,r0
    regs->r[0] = (uint32_t)(1405);
    // 0x8c07fde0: mov.b @(r0,r1),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c07fde2: add #3,r1
    regs->r[1] += (uint32_t)(3);
    // 0x8c07fde4: mov.w 0x8c07fdfe,r0
    regs->r[0] = (uint32_t)(924);
    // 0x8c07fde6: mov.w r1,@(r0,r3)
    hal_mem_write16(regs->r[3] + regs->r[0], (uint16_t)(regs->r[1]));
    // 0x8c07fde8: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fdea: mov.w 0x8c07fe00,r0
    regs->r[0] = (uint32_t)(1184);
    // 0x8c07fdec: mov.l @(r0,r3),r0
    regs->r[0] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c07fdee: or #16,r0
    regs->r[0] |= 16u;
    // 0x8c07fdf0: mov.w 0x8c07fe00,r1
    regs->r[1] = (uint32_t)(1184);
    // 0x8c07fdf2: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c07fdf4: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    // 0x8c07fdf6: bra 0x8c07fe20
    regs->cycles += 23;
    {
        // 0x8c07fdf8: nop (delay slot)
        goto L_8c07fe20;
    }
L_8c07fe0c:
    // block 0x8c07fe0c fp mode pr=? sz=?
    // 0x8c07fe0c: mov.l @(60,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 60u);
    // 0x8c07fe0e: mov #19,r0
    regs->r[0] = (uint32_t)(19);
    // 0x8c07fe10: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + regs->r[0]))));
    // 0x8c07fe12: mov.w 0x8c07fe6c,r0
    regs->r[0] = (uint32_t)(1287);
    // 0x8c07fe14: mov.b r1,@(r0,r3)
    hal_mem_write8(regs->r[3] + regs->r[0], (uint8_t)(regs->r[1]));
    // 0x8c07fe16: mov.l @r15,r0
    regs->r[0] = hal_mem_read32(regs->r[15]);
    // 0x8c07fe18: add #64,r15
    regs->r[15] += (uint32_t)(64);
    // 0x8c07fe1a: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 10u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c07fe20:
    // block 0x8c07fe20 fp mode pr=? sz=?
    // 0x8c07fe20: mov.l @(28,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 28u);
    // 0x8c07fe22: add #24,r3
    regs->r[3] += (uint32_t)(24);
    // 0x8c07fe24: mov.l r3,@(28,r15)
    hal_mem_write32(regs->r[15] + 28u, regs->r[3]);
    regs->cycles += 3;
L_8c07fe26:
    // block 0x8c07fe26 fp mode pr=? sz=?
    // 0x8c07fe26: mov #36,r0
    regs->r[0] = (uint32_t)(36);
    // 0x8c07fe28: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07fe2a: add #1,r2
    regs->r[2] += (uint32_t)(1);
    // 0x8c07fe2c: mov #36,r0
    regs->r[0] = (uint32_t)(36);
    // 0x8c07fe2e: mov.w r2,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[2]));
    regs->cycles += 5;
L_8c07fe30:
    // block 0x8c07fe30 fp mode pr=? sz=?
    // 0x8c07fe30: mov #36,r0
    regs->r[0] = (uint32_t)(36);
    // 0x8c07fe32: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07fe34: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c07fe36: mov.l @(52,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 52u);
    // 0x8c07fe38: cmp/ge r2,r3
    regs->t = (int32_t)(regs->r[3]) >= (int32_t)(regs->r[2]);
    // 0x8c07fe3a: bt 0x8c07fe40
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c07fe40; }
L_8c07fe3c:
    // block 0x8c07fe3c fp mode pr=? sz=?
    // 0x8c07fe3c: bra 0x8c07f850
    regs->cycles += 2;
    {
        // 0x8c07fe3e: nop (delay slot)
        if (calls->poll) calls->poll(calls->context, 0x8c07f850u, regs); goto L_8c07f850;
    }
L_8c07fe40:
    // block 0x8c07fe40 fp mode pr=? sz=?
    // 0x8c07fe40: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07fe42: mov.w @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07fe44: add #1,r1
    regs->r[1] += (uint32_t)(1);
    // 0x8c07fe46: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07fe48: mov.w r1,@(r0,r15)
    hal_mem_write16(regs->r[15] + regs->r[0], (uint16_t)(regs->r[1]));
    regs->cycles += 5;
L_8c07fe4a:
    // block 0x8c07fe4a fp mode pr=? sz=?
    // 0x8c07fe4a: mov #38,r0
    regs->r[0] = (uint32_t)(38);
    // 0x8c07fe4c: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07fe4e: mov #34,r0
    regs->r[0] = (uint32_t)(34);
    // 0x8c07fe50: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + regs->r[0]))));
    // 0x8c07fe52: cmp/hs r2,r3
    regs->t = regs->r[3] >= regs->r[2];
    // 0x8c07fe54: bt 0x8c07fe5a
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c07fe5a; }
L_8c07fe56:
    // block 0x8c07fe56 fp mode pr=? sz=?
    // 0x8c07fe56: bra 0x8c07f7c4
    regs->cycles += 2;
    {
        // 0x8c07fe58: nop (delay slot)
        if (calls->poll) calls->poll(calls->context, 0x8c07f7c4u, regs); goto L_8c07f7c4;
    }
L_8c07fe5a:
    // block 0x8c07fe5a fp mode pr=? sz=?
    // 0x8c07fe5a: mov.l 0x8c07fe70,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c07fe5c: add #64,r15
    regs->r[15] += (uint32_t)(64);
    // 0x8c07fe5e: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080120: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080120(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080120:
    // block 0x8c080120 fp mode pr=? sz=?
    // 0x8c080120: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080122: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c080124: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c080126: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080128: mov.b r0,@(7,r15)
    hal_mem_write8(regs->r[15] + 7u, (uint8_t)(regs->r[0]));
    // 0x8c08012a: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c08012c: mov.b r0,@(6,r15)
    hal_mem_write8(regs->r[15] + 6u, (uint8_t)(regs->r[0]));
    // 0x8c08012e: mov.l 0x8c080188,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c080130: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c080132: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080134: mov.w 0x8c080180,r1
    regs->r[1] = (uint32_t)(1164);
    // 0x8c080136: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c080138: tst #128,r0
    regs->t = (regs->r[0] & 128u) == 0;
    // 0x8c08013a: bt 0x8c080144
    regs->cycles += 14;
    if (regs->t) { regs->cycles += 1; goto L_8c080144; }
L_8c08013c:
    // block 0x8c08013c fp mode pr=? sz=?
    // 0x8c08013c: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c08013e: mov.b r0,@(7,r15)
    hal_mem_write8(regs->r[15] + 7u, (uint8_t)(regs->r[0]));
    // 0x8c080140: bra 0x8c08019c
    regs->cycles += 4;
    {
        // 0x8c080142: nop (delay slot)
        goto L_8c08019c;
    }
L_8c080144:
    // block 0x8c080144 fp mode pr=? sz=?
    // 0x8c080144: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080146: mov.w 0x8c080182,r2
    regs->r[2] = (uint32_t)(256);
    // 0x8c080148: mov.w 0x8c080180,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c08014a: mov.l @(r0,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c08014c: tst r2,r3
    regs->t = (regs->r[3] & regs->r[2]) == 0;
    // 0x8c08014e: bt 0x8c080158
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c080158; }
L_8c080150:
    // block 0x8c080150 fp mode pr=? sz=?
    // 0x8c080150: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c080152: mov.b r0,@(7,r15)
    hal_mem_write8(regs->r[15] + 7u, (uint8_t)(regs->r[0]));
    // 0x8c080154: bra 0x8c08019c
    regs->cycles += 4;
    {
        // 0x8c080156: nop (delay slot)
        goto L_8c08019c;
    }
L_8c080158:
    // block 0x8c080158 fp mode pr=? sz=?
    // 0x8c080158: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08015a: mov.w 0x8c080184,r1
    regs->r[1] = (uint32_t)(512);
    // 0x8c08015c: mov.w 0x8c080180,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c08015e: mov.l @(r0,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c080160: tst r1,r3
    regs->t = (regs->r[3] & regs->r[1]) == 0;
    // 0x8c080162: bt 0x8c08016c
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c08016c; }
L_8c080164:
    // block 0x8c080164 fp mode pr=? sz=?
    // 0x8c080164: mov #2,r0
    regs->r[0] = (uint32_t)(2);
    // 0x8c080166: mov.b r0,@(7,r15)
    hal_mem_write8(regs->r[15] + 7u, (uint8_t)(regs->r[0]));
    // 0x8c080168: bra 0x8c08019c
    regs->cycles += 4;
    {
        // 0x8c08016a: nop (delay slot)
        goto L_8c08019c;
    }
L_8c08016c:
    // block 0x8c08016c fp mode pr=? sz=?
    // 0x8c08016c: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08016e: mov.w 0x8c080186,r2
    regs->r[2] = (uint32_t)(1024);
    // 0x8c080170: mov.w 0x8c080180,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c080172: mov.l @(r0,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c080174: tst r2,r3
    regs->t = (regs->r[3] & regs->r[2]) == 0;
    // 0x8c080176: bt 0x8c08018c
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c08018c; }
L_8c080178:
    // block 0x8c080178 fp mode pr=? sz=?
    // 0x8c080178: mov #3,r0
    regs->r[0] = (uint32_t)(3);
    // 0x8c08017a: mov.b r0,@(7,r15)
    hal_mem_write8(regs->r[15] + 7u, (uint8_t)(regs->r[0]));
    // 0x8c08017c: bra 0x8c08019c
    regs->cycles += 4;
    {
        // 0x8c08017e: nop (delay slot)
        goto L_8c08019c;
    }
L_8c08018c:
    // block 0x8c08018c fp mode pr=? sz=?
    // 0x8c08018c: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08018e: mov.w 0x8c0801b0,r1
    regs->r[1] = (uint32_t)(2048);
    // 0x8c080190: mov.w 0x8c0801b2,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c080192: mov.l @(r0,r3),r3
    regs->r[3] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c080194: tst r1,r3
    regs->t = (regs->r[3] & regs->r[1]) == 0;
    // 0x8c080196: bt 0x8c08019c
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c08019c; }
L_8c080198:
    // block 0x8c080198 fp mode pr=? sz=?
    // 0x8c080198: mov #4,r0
    regs->r[0] = (uint32_t)(4);
    // 0x8c08019a: mov.b r0,@(7,r15)
    hal_mem_write8(regs->r[15] + 7u, (uint8_t)(regs->r[0]));
    regs->cycles += 2;
L_8c08019c:
    // block 0x8c08019c fp mode pr=? sz=?
    // 0x8c08019c: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08019e: mov.l @(28,r3),r2
    regs->r[2] = hal_mem_read32(regs->r[3] + 28u);
    // 0x8c0801a0: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c0801a2: bt 0x8c0801b4
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0801b4; }
L_8c0801a4:
    // block 0x8c0801a4 fp mode pr=? sz=?
    // 0x8c0801a4: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0801a6: bsr 0x8c07fe74
    regs->cycles += 3;
    {
        regs->pr = 0x8c0801aau;
        // 0x8c0801a8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07fe74u, regs);
        }
    }
L_8c0801aa:;
    // 0x8c0801aa: mov.b r0,@(6,r15)
    hal_mem_write8(regs->r[15] + 6u, (uint8_t)(regs->r[0]));
    // 0x8c0801ac: bra 0x8c0801d0
    regs->cycles += 3;
    {
        // 0x8c0801ae: nop (delay slot)
        goto L_8c0801d0;
    }
L_8c0801b4:
    // block 0x8c0801b4 fp mode pr=? sz=?
    // 0x8c0801b4: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0801b6: mov.w 0x8c08024c,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0801b8: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c0801ba: mov.l 0x8c080250,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c0801bc: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c0801c0u;
        // 0x8c0801be: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c0801c0:;
    // 0x8c0801c0: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0801c2: bsr 0x8c07f67e
    regs->cycles += 3;
    {
        regs->pr = 0x8c0801c6u;
        // 0x8c0801c4: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f67eu, regs);
        }
    }
L_8c0801c6:;
    // 0x8c0801c6: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c0801c8: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0801ca: bsr 0x8c07feda
    regs->cycles += 4;
    {
        regs->pr = 0x8c0801ceu;
        // 0x8c0801cc: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07fedau, regs);
        }
    }
L_8c0801ce:;
    // 0x8c0801ce: mov.b r0,@(6,r15)
    hal_mem_write8(regs->r[15] + 6u, (uint8_t)(regs->r[0]));
    regs->cycles += 1;
L_8c0801d0:
    // block 0x8c0801d0 fp mode pr=? sz=?
    // 0x8c0801d0: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c0801d2: mov.b @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 6u))));
    // 0x8c0801d4: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0801d6: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0801d8: shll2 r6
    regs->r[6] <<= 2;
    // 0x8c0801da: mov.b @(7,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 7u))));
    // 0x8c0801dc: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0801de: mov r0,r3
    regs->r[3] = regs->r[0];
    // 0x8c0801e0: shll r0
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    // 0x8c0801e2: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c0801e4: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c0801e6: mov.l 0x8c080254,r3
    regs->r[3] = 0x8c12a524u;
    // 0x8c0801e8: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c0801ea: add r3,r6
    regs->r[6] += regs->r[3];
    // 0x8c0801ec: mov.l @r6,r6
    regs->r[6] = hal_mem_read32(regs->r[6]);
    // 0x8c0801ee: mov.b @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 6u))));
    // 0x8c0801f0: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0801f2: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c0801f4: shll2 r5
    regs->r[5] <<= 2;
    // 0x8c0801f6: mov.b @(7,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 7u))));
    // 0x8c0801f8: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0801fa: mov r0,r3
    regs->r[3] = regs->r[0];
    // 0x8c0801fc: shll r0
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    // 0x8c0801fe: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c080200: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c080202: mov.l 0x8c080258,r3
    regs->r[3] = 0x8c12a4e8u;
    // 0x8c080204: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c080206: add r3,r5
    regs->r[5] += regs->r[3];
    // 0x8c080208: mov.l @r5,r5
    regs->r[5] = hal_mem_read32(regs->r[5]);
    // 0x8c08020a: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08020c: bsr 0x8c07f724
    regs->cycles += 32;
    {
        regs->pr = 0x8c080210u;
        // 0x8c08020e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080210:;
    // 0x8c080210: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c080212: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080214: mov.l @(28,r3),r2
    regs->r[2] = hal_mem_read32(regs->r[3] + 28u);
    // 0x8c080216: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c080218: bf 0x8c080242
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c080242; }
L_8c08021a:
    // block 0x8c08021a fp mode pr=? sz=?
    // 0x8c08021a: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08021c: mov.l @(36,r2),r3
    regs->r[3] = hal_mem_read32(regs->r[2] + 36u);
    // 0x8c08021e: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c080220: bf 0x8c080242
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; goto L_8c080242; }
L_8c080222:
    // block 0x8c080222 fp mode pr=? sz=?
    // 0x8c080222: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c080224: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080226: mov.l 0x8c08025c,r3
    regs->r[3] = 0x0000ffffu;
    // 0x8c080228: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c08022a: bt 0x8c080242
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080242; }
L_8c08022c:
    // block 0x8c08022c fp mode pr=? sz=?
    // 0x8c08022c: mov.l @(8,r15),r7
    regs->r[7] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08022e: mov.b @(7,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 7u))));
    // 0x8c080230: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c080232: mov.b @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 6u))));
    // 0x8c080234: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c080236: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080238: mov.w 0x8c08024e,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c08023a: mov.w @(r0,r4),r4
    regs->r[4] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[4] + regs->r[0]))));
    // 0x8c08023c: mov.l 0x8c080260,r2
    regs->r[2] = 0x8c0a5a80u;
    // 0x8c08023e: jsr @r2
    regs->cycles += 11;
    {
        regs->pr = 0x8c080242u;
        // 0x8c080240: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a5a80u, regs);
        }
    }
L_8c080242:
    // block 0x8c080242 fp mode pr=? sz=?
    // 0x8c080242: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c080244: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c080246: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C08026C: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c08026c(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c08026c:
    // block 0x8c08026c fp mode pr=? sz=?
    // 0x8c08026c: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c08026e: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c080270: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c080272: mov.l 0x8c080294,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c080274: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c080276: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080278: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c08027a: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c08027c: mov.b r0,@(2,r15)
    hal_mem_write8(regs->r[15] + 2u, (uint8_t)(regs->r[0]));
    // 0x8c08027e: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080280: mov.w 0x8c080292,r1
    regs->r[1] = (uint32_t)(1176);
    // 0x8c080282: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c080284: tst #32,r0
    regs->t = (regs->r[0] & 32u) == 0;
    // 0x8c080286: bt 0x8c080298
    regs->cycles += 14;
    if (regs->t) { regs->cycles += 1; goto L_8c080298; }
L_8c080288:
    // block 0x8c080288 fp mode pr=? sz=?
    // 0x8c080288: mov.l 0x8c080294,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c08028a: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c08028c: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c080298:
    // block 0x8c080298 fp mode pr=? sz=?
    // 0x8c080298: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08029a: mov.w 0x8c080316,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c08029c: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c08029e: mov.l 0x8c08031c,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c0802a0: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c0802a4u;
        // 0x8c0802a2: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c0802a4:;
    // 0x8c0802a4: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0802a6: bsr 0x8c07f67e
    regs->cycles += 3;
    {
        regs->pr = 0x8c0802aau;
        // 0x8c0802a8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f67eu, regs);
        }
    }
L_8c0802aa:;
    // 0x8c0802aa: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c0802ac: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0802ae: bsr 0x8c07fe74
    regs->cycles += 4;
    {
        regs->pr = 0x8c0802b2u;
        // 0x8c0802b0: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07fe74u, regs);
        }
    }
L_8c0802b2:;
    // 0x8c0802b2: mov.b r0,@(2,r15)
    hal_mem_write8(regs->r[15] + 2u, (uint8_t)(regs->r[0]));
    // 0x8c0802b4: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0802b6: bsr 0x8c080e40
    regs->cycles += 4;
    {
        regs->pr = 0x8c0802bau;
        // 0x8c0802b8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c080e40u, regs);
        }
    }
L_8c0802ba:;
    // 0x8c0802ba: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0802bc: mov.l 0x8c080320,r3
    regs->r[3] = 0x00380000u;
    // 0x8c0802be: mov.w 0x8c080318,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c0802c0: mov.l @(r0,r2),r1
    regs->r[1] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c0802c2: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c0802c4: bt 0x8c0802d4
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0802d4; }
L_8c0802c6:
    // block 0x8c0802c6 fp mode pr=? sz=?
    // 0x8c0802c6: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0802c8: mov.w 0x8c08031a,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0802ca: mov.l @(r0,r2),r0
    regs->r[0] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c0802cc: or #2,r0
    regs->r[0] |= 2u;
    // 0x8c0802ce: mov.w 0x8c08031a,r1
    regs->r[1] = (uint32_t)(1176);
    // 0x8c0802d0: add r2,r1
    regs->r[1] += regs->r[2];
    // 0x8c0802d2: mov.l r0,@r1
    hal_mem_write32(regs->r[1], regs->r[0]);
    regs->cycles += 7;
L_8c0802d4:
    // block 0x8c0802d4 fp mode pr=? sz=?
    // 0x8c0802d4: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0802d6: mov.w 0x8c08031a,r1
    regs->r[1] = (uint32_t)(1176);
    // 0x8c0802d8: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c0802da: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c0802dc: bt 0x8c080306
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080306; }
L_8c0802de:
    // block 0x8c0802de fp mode pr=? sz=?
    // 0x8c0802de: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c0802e0: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0802e2: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c0802e4: bt 0x8c0802ee
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0802ee; }
L_8c0802e6:
    // block 0x8c0802e6 fp mode pr=? sz=?
    // 0x8c0802e6: mov #3,r0
    regs->r[0] = (uint32_t)(3);
    // 0x8c0802e8: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c0802ea: bra 0x8c080302
    regs->cycles += 4;
    {
        // 0x8c0802ec: nop (delay slot)
        goto L_8c080302;
    }
L_8c0802ee:
    // block 0x8c0802ee fp mode pr=? sz=?
    // 0x8c0802ee: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c0802f0: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0802f2: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c0802f4: bt 0x8c0802fe
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0802fe; }
L_8c0802f6:
    // block 0x8c0802f6 fp mode pr=? sz=?
    // 0x8c0802f6: mov #2,r0
    regs->r[0] = (uint32_t)(2);
    // 0x8c0802f8: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c0802fa: bra 0x8c080302
    regs->cycles += 4;
    {
        // 0x8c0802fc: nop (delay slot)
        goto L_8c080302;
    }
L_8c0802fe:
    // block 0x8c0802fe fp mode pr=? sz=?
    // 0x8c0802fe: mov #2,r0
    regs->r[0] = (uint32_t)(2);
    // 0x8c080300: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    regs->cycles += 2;
L_8c080302:
    // block 0x8c080302 fp mode pr=? sz=?
    // 0x8c080302: bra 0x8c080338
    regs->cycles += 2;
    {
        // 0x8c080304: nop (delay slot)
        goto L_8c080338;
    }
L_8c080306:
    // block 0x8c080306 fp mode pr=? sz=?
    // 0x8c080306: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c080308: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c08030a: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c08030c: bt 0x8c080324
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c080324; }
L_8c08030e:
    // block 0x8c08030e fp mode pr=? sz=?
    // 0x8c08030e: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080310: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c080312: bra 0x8c080338
    regs->cycles += 4;
    {
        // 0x8c080314: nop (delay slot)
        goto L_8c080338;
    }
L_8c080324:
    // block 0x8c080324 fp mode pr=? sz=?
    // 0x8c080324: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c080326: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080328: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c08032a: bt 0x8c080334
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c080334; }
L_8c08032c:
    // block 0x8c08032c fp mode pr=? sz=?
    // 0x8c08032c: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c08032e: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c080330: bra 0x8c080338
    regs->cycles += 4;
    {
        // 0x8c080332: nop (delay slot)
        goto L_8c080338;
    }
L_8c080334:
    // block 0x8c080334 fp mode pr=? sz=?
    // 0x8c080334: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c080336: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    regs->cycles += 2;
L_8c080338:
    // block 0x8c080338 fp mode pr=? sz=?
    // 0x8c080338: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c08033a: mov.b @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 2u))));
    // 0x8c08033c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c08033e: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c080340: shll2 r6
    regs->r[6] <<= 2;
    // 0x8c080342: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c080344: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c080346: mov r0,r3
    regs->r[3] = regs->r[0];
    // 0x8c080348: shll r0
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    // 0x8c08034a: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c08034c: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c08034e: mov.l 0x8c0803bc,r3
    regs->r[3] = 0x8c12a524u;
    // 0x8c080350: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c080352: add r3,r6
    regs->r[6] += regs->r[3];
    // 0x8c080354: mov.l @r6,r6
    regs->r[6] = hal_mem_read32(regs->r[6]);
    // 0x8c080356: mov.b @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 2u))));
    // 0x8c080358: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c08035a: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c08035c: shll2 r5
    regs->r[5] <<= 2;
    // 0x8c08035e: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c080360: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c080362: mov r0,r3
    regs->r[3] = regs->r[0];
    // 0x8c080364: shll r0
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    // 0x8c080366: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c080368: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c08036a: mov.l 0x8c0803c0,r3
    regs->r[3] = 0x8c12a4e8u;
    // 0x8c08036c: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c08036e: add r3,r5
    regs->r[5] += regs->r[3];
    // 0x8c080370: mov.l @r5,r5
    regs->r[5] = hal_mem_read32(regs->r[5]);
    // 0x8c080372: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080374: bsr 0x8c07f724
    regs->cycles += 32;
    {
        regs->pr = 0x8c080378u;
        // 0x8c080376: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080378:;
    // 0x8c080378: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c08037a: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c08037c: mov.l 0x8c0803c4,r3
    regs->r[3] = 0x0000ffffu;
    // 0x8c08037e: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c080380: bt 0x8c0803a0
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0803a0; }
L_8c080382:
    // block 0x8c080382 fp mode pr=? sz=?
    // 0x8c080382: mov.l @(8,r15),r7
    regs->r[7] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080384: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c080386: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c080388: mov.b @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 2u))));
    // 0x8c08038a: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c08038c: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08038e: mov.w 0x8c0803b8,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c080390: mov.w @(r0,r4),r4
    regs->r[4] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[4] + regs->r[0]))));
    // 0x8c080392: mov.l 0x8c0803c8,r3
    regs->r[3] = 0x8c0a5a80u;
    // 0x8c080394: jsr @r3
    regs->cycles += 11;
    {
        regs->pr = 0x8c080398u;
        // 0x8c080396: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a5a80u, regs);
        }
    }
L_8c080398:;
    // 0x8c080398: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08039a: mov.l 0x8c0803cc,r3
    regs->r[3] = 0x8c077f92u;
    // 0x8c08039c: jsr @r3
    regs->cycles += 4;
    {
        regs->pr = 0x8c0803a0u;
        // 0x8c08039e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c077f92u, regs);
        }
    }
L_8c0803a0:
    // block 0x8c0803a0 fp mode pr=? sz=?
    // 0x8c0803a0: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0803a2: mov #-3,r2
    regs->r[2] = (uint32_t)((-3));
    // 0x8c0803a4: mov.w 0x8c0803ba,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0803a6: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c0803a8: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0803aa: mov.w 0x8c0803ba,r0
    regs->r[0] = (uint32_t)(1176);
    // 0x8c0803ac: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c0803ae: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c0803b0: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c0803b2: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 12u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0803D8: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0803d8(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0803d8:
    // block 0x8c0803d8 fp mode pr=? sz=?
    // 0x8c0803d8: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c0803da: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c0803dc: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c0803de: mov.l 0x8c080434,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c0803e0: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c0803e2: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0803e4: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c0803e6: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0803e8: mov.w 0x8c080430,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0803ea: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c0803ec: mov.l 0x8c080438,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c0803ee: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c0803f2u;
        // 0x8c0803f0: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c0803f2:;
    // 0x8c0803f2: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0803f4: bsr 0x8c07f67e
    regs->cycles += 3;
    {
        regs->pr = 0x8c0803f8u;
        // 0x8c0803f6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f67eu, regs);
        }
    }
L_8c0803f8:;
    // 0x8c0803f8: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c0803fa: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0803fc: bsr 0x8c07feda
    regs->cycles += 4;
    {
        regs->pr = 0x8c080400u;
        // 0x8c0803fe: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07fedau, regs);
        }
    }
L_8c080400:;
    // 0x8c080400: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c080402: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c080404: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080406: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c080408: bt 0x8c080444
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080444; }
L_8c08040a:
    // block 0x8c08040a fp mode pr=? sz=?
    // 0x8c08040a: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c08040c: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c08040e: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c080410: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c080412: shll2 r6
    regs->r[6] <<= 2;
    // 0x8c080414: mov.l 0x8c08043c,r0
    regs->r[0] = 0x8c12a4acu;
    // 0x8c080416: mov.l @(r0,r6),r6
    regs->r[6] = hal_mem_read32(regs->r[6] + regs->r[0]);
    // 0x8c080418: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c08041a: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c08041c: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c08041e: shll2 r5
    regs->r[5] <<= 2;
    // 0x8c080420: mov.l 0x8c080440,r0
    regs->r[0] = 0x8c12a470u;
    // 0x8c080422: mov.l @(r0,r5),r5
    regs->r[5] = hal_mem_read32(regs->r[5] + regs->r[0]);
    // 0x8c080424: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080426: bsr 0x8c07f724
    regs->cycles += 16;
    {
        regs->pr = 0x8c08042au;
        // 0x8c080428: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c08042a:;
    // 0x8c08042a: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c08042c: bra 0x8c08046c
    regs->cycles += 3;
    {
        // 0x8c08042e: nop (delay slot)
        goto L_8c08046c;
    }
L_8c080444:
    // block 0x8c080444 fp mode pr=? sz=?
    // 0x8c080444: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c080446: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080448: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c08044a: bt 0x8c08045e
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c08045e; }
L_8c08044c:
    // block 0x8c08044c fp mode pr=? sz=?
    // 0x8c08044c: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c08044e: mov #5,r6
    regs->r[6] = (uint32_t)(5);
    // 0x8c080450: mov.l 0x8c080480,r5
    regs->r[5] = 0x8c129888u;
    // 0x8c080452: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080454: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c080458u;
        // 0x8c080456: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080458:;
    // 0x8c080458: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c08045a: bra 0x8c08046c
    regs->cycles += 3;
    {
        // 0x8c08045c: nop (delay slot)
        goto L_8c08046c;
    }
L_8c08045e:
    // block 0x8c08045e fp mode pr=? sz=?
    // 0x8c08045e: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080460: mov #10,r6
    regs->r[6] = (uint32_t)(10);
    // 0x8c080462: mov.l 0x8c080484,r5
    regs->r[5] = 0x8c129798u;
    // 0x8c080464: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080466: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c08046au;
        // 0x8c080468: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c08046a:;
    // 0x8c08046a: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    regs->cycles += 1;
L_8c08046c:
    // block 0x8c08046c fp mode pr=? sz=?
    // 0x8c08046c: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c08046e: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c080470: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080488: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080488(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080488:
    // block 0x8c080488 fp mode pr=? sz=?
    // 0x8c080488: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c08048a: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c08048c: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c08048e: mov.l 0x8c0804fc,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c080490: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c080492: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080494: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c080496: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080498: mov.w 0x8c0804fa,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c08049a: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c08049c: mov.l 0x8c080500,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c08049e: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c0804a2u;
        // 0x8c0804a0: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c0804a2:;
    // 0x8c0804a2: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0804a4: bsr 0x8c07f67e
    regs->cycles += 3;
    {
        regs->pr = 0x8c0804a8u;
        // 0x8c0804a6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f67eu, regs);
        }
    }
L_8c0804a8:;
    // 0x8c0804a8: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c0804aa: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0804ac: bsr 0x8c07feda
    regs->cycles += 4;
    {
        regs->pr = 0x8c0804b0u;
        // 0x8c0804ae: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07fedau, regs);
        }
    }
L_8c0804b0:;
    // 0x8c0804b0: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c0804b2: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c0804b4: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0804b6: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c0804b8: bt 0x8c0804e0
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0804e0; }
L_8c0804ba:
    // block 0x8c0804ba fp mode pr=? sz=?
    // 0x8c0804ba: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c0804bc: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c0804be: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0804c0: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0804c2: shll2 r6
    regs->r[6] <<= 2;
    // 0x8c0804c4: mov.l 0x8c080504,r0
    regs->r[0] = 0x8c12a4acu;
    // 0x8c0804c6: mov.l @(r0,r6),r6
    regs->r[6] = hal_mem_read32(regs->r[6] + regs->r[0]);
    // 0x8c0804c8: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c0804ca: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0804cc: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c0804ce: shll2 r5
    regs->r[5] <<= 2;
    // 0x8c0804d0: mov.l 0x8c080508,r0
    regs->r[0] = 0x8c12a470u;
    // 0x8c0804d2: mov.l @(r0,r5),r5
    regs->r[5] = hal_mem_read32(regs->r[5] + regs->r[0]);
    // 0x8c0804d4: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0804d6: bsr 0x8c07f724
    regs->cycles += 16;
    {
        regs->pr = 0x8c0804dau;
        // 0x8c0804d8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c0804da:;
    // 0x8c0804da: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c0804dc: bra 0x8c08051e
    regs->cycles += 3;
    {
        // 0x8c0804de: nop (delay slot)
        goto L_8c08051e;
    }
L_8c0804e0:
    // block 0x8c0804e0 fp mode pr=? sz=?
    // 0x8c0804e0: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c0804e2: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0804e4: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c0804e6: bt 0x8c080510
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c080510; }
L_8c0804e8:
    // block 0x8c0804e8 fp mode pr=? sz=?
    // 0x8c0804e8: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c0804ea: mov #5,r6
    regs->r[6] = (uint32_t)(5);
    // 0x8c0804ec: mov.l 0x8c08050c,r5
    regs->r[5] = 0x8c129888u;
    // 0x8c0804ee: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0804f0: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c0804f4u;
        // 0x8c0804f2: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c0804f4:;
    // 0x8c0804f4: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c0804f6: bra 0x8c08051e
    regs->cycles += 3;
    {
        // 0x8c0804f8: nop (delay slot)
        goto L_8c08051e;
    }
L_8c080510:
    // block 0x8c080510 fp mode pr=? sz=?
    // 0x8c080510: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080512: mov #10,r6
    regs->r[6] = (uint32_t)(10);
    // 0x8c080514: mov.l 0x8c080530,r5
    regs->r[5] = 0x8c129798u;
    // 0x8c080516: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080518: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c08051cu;
        // 0x8c08051a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c08051c:;
    // 0x8c08051c: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    regs->cycles += 1;
L_8c08051e:
    // block 0x8c08051e fp mode pr=? sz=?
    // 0x8c08051e: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c080520: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c080522: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080534: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080534(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080534:
    // block 0x8c080534 fp mode pr=? sz=?
    // 0x8c080534: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080536: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c080538: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c08053a: mov.l 0x8c0805a8,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c08053c: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c08053e: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080540: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c080542: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080544: mov.w 0x8c0805a6,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c080546: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c080548: mov.l 0x8c0805ac,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c08054a: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c08054eu;
        // 0x8c08054c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c08054e:;
    // 0x8c08054e: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c080550: bsr 0x8c07f67e
    regs->cycles += 3;
    {
        regs->pr = 0x8c080554u;
        // 0x8c080552: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f67eu, regs);
        }
    }
L_8c080554:;
    // 0x8c080554: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c080556: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c080558: bsr 0x8c07feda
    regs->cycles += 4;
    {
        regs->pr = 0x8c08055cu;
        // 0x8c08055a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07fedau, regs);
        }
    }
L_8c08055c:;
    // 0x8c08055c: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c08055e: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c080560: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080562: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c080564: bt 0x8c08058c
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c08058c; }
L_8c080566:
    // block 0x8c080566 fp mode pr=? sz=?
    // 0x8c080566: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080568: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c08056a: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c08056c: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c08056e: shll2 r6
    regs->r[6] <<= 2;
    // 0x8c080570: mov.l 0x8c0805b0,r0
    regs->r[0] = 0x8c12a4acu;
    // 0x8c080572: mov.l @(r0,r6),r6
    regs->r[6] = hal_mem_read32(regs->r[6] + regs->r[0]);
    // 0x8c080574: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c080576: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c080578: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c08057a: shll2 r5
    regs->r[5] <<= 2;
    // 0x8c08057c: mov.l 0x8c0805b4,r0
    regs->r[0] = 0x8c12a470u;
    // 0x8c08057e: mov.l @(r0,r5),r5
    regs->r[5] = hal_mem_read32(regs->r[5] + regs->r[0]);
    // 0x8c080580: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080582: bsr 0x8c07f724
    regs->cycles += 16;
    {
        regs->pr = 0x8c080586u;
        // 0x8c080584: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080586:;
    // 0x8c080586: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c080588: bra 0x8c0805ca
    regs->cycles += 3;
    {
        // 0x8c08058a: nop (delay slot)
        goto L_8c0805ca;
    }
L_8c08058c:
    // block 0x8c08058c fp mode pr=? sz=?
    // 0x8c08058c: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c08058e: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080590: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c080592: bt 0x8c0805bc
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0805bc; }
L_8c080594:
    // block 0x8c080594 fp mode pr=? sz=?
    // 0x8c080594: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080596: mov #5,r6
    regs->r[6] = (uint32_t)(5);
    // 0x8c080598: mov.l 0x8c0805b8,r5
    regs->r[5] = 0x8c129888u;
    // 0x8c08059a: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08059c: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c0805a0u;
        // 0x8c08059e: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c0805a0:;
    // 0x8c0805a0: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c0805a2: bra 0x8c0805ca
    regs->cycles += 3;
    {
        // 0x8c0805a4: nop (delay slot)
        goto L_8c0805ca;
    }
L_8c0805bc:
    // block 0x8c0805bc fp mode pr=? sz=?
    // 0x8c0805bc: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c0805be: mov #10,r6
    regs->r[6] = (uint32_t)(10);
    // 0x8c0805c0: mov.l 0x8c0805dc,r5
    regs->r[5] = 0x8c129798u;
    // 0x8c0805c2: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0805c4: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c0805c8u;
        // 0x8c0805c6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c0805c8:;
    // 0x8c0805c8: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    regs->cycles += 1;
L_8c0805ca:
    // block 0x8c0805ca fp mode pr=? sz=?
    // 0x8c0805ca: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c0805cc: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c0805ce: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0805E0: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0805e0(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0805e0:
    // block 0x8c0805e0 fp mode pr=? sz=?
    // 0x8c0805e0: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c0805e2: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c0805e4: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c0805e6: mov.l 0x8c080654,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c0805e8: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c0805ea: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0805ec: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c0805ee: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0805f0: mov.w 0x8c080652,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0805f2: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c0805f4: mov.l 0x8c080658,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c0805f6: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c0805fau;
        // 0x8c0805f8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c0805fa:;
    // 0x8c0805fa: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0805fc: bsr 0x8c07f67e
    regs->cycles += 3;
    {
        regs->pr = 0x8c080600u;
        // 0x8c0805fe: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f67eu, regs);
        }
    }
L_8c080600:;
    // 0x8c080600: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c080602: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c080604: bsr 0x8c07feda
    regs->cycles += 4;
    {
        regs->pr = 0x8c080608u;
        // 0x8c080606: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07fedau, regs);
        }
    }
L_8c080608:;
    // 0x8c080608: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c08060a: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c08060c: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c08060e: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c080610: bt 0x8c080638
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c080638; }
L_8c080612:
    // block 0x8c080612 fp mode pr=? sz=?
    // 0x8c080612: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080614: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c080616: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c080618: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c08061a: shll2 r6
    regs->r[6] <<= 2;
    // 0x8c08061c: mov.l 0x8c08065c,r0
    regs->r[0] = 0x8c12a4d0u;
    // 0x8c08061e: mov.l @(r0,r6),r6
    regs->r[6] = hal_mem_read32(regs->r[6] + regs->r[0]);
    // 0x8c080620: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c080622: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c080624: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c080626: shll2 r5
    regs->r[5] <<= 2;
    // 0x8c080628: mov.l 0x8c080660,r0
    regs->r[0] = 0x8c12a494u;
    // 0x8c08062a: mov.l @(r0,r5),r5
    regs->r[5] = hal_mem_read32(regs->r[5] + regs->r[0]);
    // 0x8c08062c: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08062e: bsr 0x8c07f724
    regs->cycles += 16;
    {
        regs->pr = 0x8c080632u;
        // 0x8c080630: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080632:;
    // 0x8c080632: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c080634: bra 0x8c080676
    regs->cycles += 3;
    {
        // 0x8c080636: nop (delay slot)
        goto L_8c080676;
    }
L_8c080638:
    // block 0x8c080638 fp mode pr=? sz=?
    // 0x8c080638: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c08063a: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c08063c: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c08063e: bt 0x8c080668
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c080668; }
L_8c080640:
    // block 0x8c080640 fp mode pr=? sz=?
    // 0x8c080640: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080642: mov #5,r6
    regs->r[6] = (uint32_t)(5);
    // 0x8c080644: mov.l 0x8c080664,r5
    regs->r[5] = 0x8c129888u;
    // 0x8c080646: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080648: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c08064cu;
        // 0x8c08064a: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c08064c:;
    // 0x8c08064c: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c08064e: bra 0x8c080676
    regs->cycles += 3;
    {
        // 0x8c080650: nop (delay slot)
        goto L_8c080676;
    }
L_8c080668:
    // block 0x8c080668 fp mode pr=? sz=?
    // 0x8c080668: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c08066a: mov #10,r6
    regs->r[6] = (uint32_t)(10);
    // 0x8c08066c: mov.l 0x8c0806b0,r5
    regs->r[5] = 0x8c129798u;
    // 0x8c08066e: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080670: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c080674u;
        // 0x8c080672: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080674:;
    // 0x8c080674: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    regs->cycles += 1;
L_8c080676:
    // block 0x8c080676 fp mode pr=? sz=?
    // 0x8c080676: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c080678: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c08067a: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080688: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080688(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080688:
    // block 0x8c080688 fp mode pr=? sz=?
    // 0x8c080688: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c08068a: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c08068c: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c08068e: mov.l 0x8c0806b4,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c080690: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c080692: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080694: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c080696: mov.l @(8,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080698: mov.l 0x8c0806b8,r2
    regs->r[2] = 0x00080000u;
    // 0x8c08069a: mov.w 0x8c0806ac,r0
    regs->r[0] = (uint32_t)(1164);
    // 0x8c08069c: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c08069e: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c0806a0: bt 0x8c0806bc
    regs->cycles += 13;
    if (regs->t) { regs->cycles += 1; goto L_8c0806bc; }
L_8c0806a2:
    // block 0x8c0806a2 fp mode pr=? sz=?
    // 0x8c0806a2: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c0806a4: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c0806a6: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0806bc:
    // block 0x8c0806bc fp mode pr=? sz=?
    // 0x8c0806bc: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0806be: mov.w 0x8c08073e,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0806c0: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c0806c2: mov.l 0x8c080740,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c0806c4: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c0806c8u;
        // 0x8c0806c6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c0806c8:;
    // 0x8c0806c8: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0806ca: mov.l 0x8c080744,r2
    regs->r[2] = 0x8c07f67eu;
    // 0x8c0806cc: jsr @r2
    regs->cycles += 4;
    {
        regs->pr = 0x8c0806d0u;
        // 0x8c0806ce: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f67eu, regs);
        }
    }
L_8c0806d0:;
    // 0x8c0806d0: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c0806d2: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0806d4: bsr 0x8c07feda
    regs->cycles += 4;
    {
        regs->pr = 0x8c0806d8u;
        // 0x8c0806d6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07fedau, regs);
        }
    }
L_8c0806d8:;
    // 0x8c0806d8: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c0806da: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c0806dc: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0806de: and #9,r0
    regs->r[0] &= 9u;
    // 0x8c0806e0: cmp/eq #9,r0
    regs->t = regs->r[0] == (uint32_t)(9);
    // 0x8c0806e2: bf 0x8c08070a
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c08070a; }
L_8c0806e4:
    // block 0x8c0806e4 fp mode pr=? sz=?
    // 0x8c0806e4: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c0806e6: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c0806e8: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0806ea: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0806ec: shll2 r6
    regs->r[6] <<= 2;
    // 0x8c0806ee: mov.l 0x8c080748,r0
    regs->r[0] = 0x8c12a4acu;
    // 0x8c0806f0: mov.l @(r0,r6),r6
    regs->r[6] = hal_mem_read32(regs->r[6] + regs->r[0]);
    // 0x8c0806f2: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c0806f4: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0806f6: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c0806f8: shll2 r5
    regs->r[5] <<= 2;
    // 0x8c0806fa: mov.l 0x8c08074c,r0
    regs->r[0] = 0x8c12a470u;
    // 0x8c0806fc: mov.l @(r0,r5),r5
    regs->r[5] = hal_mem_read32(regs->r[5] + regs->r[0]);
    // 0x8c0806fe: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080700: bsr 0x8c07f724
    regs->cycles += 16;
    {
        regs->pr = 0x8c080704u;
        // 0x8c080702: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080704:;
    // 0x8c080704: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c080706: bra 0x8c080734
    regs->cycles += 3;
    {
        // 0x8c080708: nop (delay slot)
        goto L_8c080734;
    }
L_8c08070a:
    // block 0x8c08070a fp mode pr=? sz=?
    // 0x8c08070a: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c08070c: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c08070e: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c080710: bt 0x8c080724
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c080724; }
L_8c080712:
    // block 0x8c080712 fp mode pr=? sz=?
    // 0x8c080712: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080714: mov #5,r6
    regs->r[6] = (uint32_t)(5);
    // 0x8c080716: mov.l 0x8c080750,r5
    regs->r[5] = 0x8c129888u;
    // 0x8c080718: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08071a: bsr 0x8c07f724
    regs->cycles += 6;
    {
        regs->pr = 0x8c08071eu;
        // 0x8c08071c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c08071e:;
    // 0x8c08071e: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c080720: bra 0x8c080734
    regs->cycles += 3;
    {
        // 0x8c080722: nop (delay slot)
        goto L_8c080734;
    }
L_8c080724:
    // block 0x8c080724 fp mode pr=? sz=?
    // 0x8c080724: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c080726: mov #10,r6
    regs->r[6] = (uint32_t)(10);
    // 0x8c080728: mov.l 0x8c080754,r5
    regs->r[5] = 0x8c129798u;
    // 0x8c08072a: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c08072c: mov.l 0x8c080758,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c08072e: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c080732u;
        // 0x8c080730: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080732:;
    // 0x8c080732: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    regs->cycles += 1;
L_8c080734:
    // block 0x8c080734 fp mode pr=? sz=?
    // 0x8c080734: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c080736: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c080738: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080764: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080764(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080764:
    // block 0x8c080764 fp mode pr=? sz=?
    // 0x8c080764: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c080766: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c080768: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c08076a: mov.l 0x8c0807c4,r0
    regs->r[0] = 0x0000ffffu;
    // 0x8c08076c: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c08076e: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c080770: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c080772: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080774: mov.w 0x8c0807c0,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c080776: mov.l @(r0,r4),r4
    regs->r[4] = hal_mem_read32(regs->r[4] + regs->r[0]);
    // 0x8c080778: mov.l 0x8c0807c8,r3
    regs->r[3] = 0x8c07a3e2u;
    // 0x8c08077a: jsr @r3
    regs->cycles += 13;
    {
        regs->pr = 0x8c08077eu;
        // 0x8c08077c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07a3e2u, regs);
        }
    }
L_8c08077e:;
    // 0x8c08077e: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c080780: mov.l 0x8c0807cc,r2
    regs->r[2] = 0x8c07f67eu;
    // 0x8c080782: jsr @r2
    regs->cycles += 4;
    {
        regs->pr = 0x8c080786u;
        // 0x8c080784: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f67eu, regs);
        }
    }
L_8c080786:;
    // 0x8c080786: mov.w r0,@(6,r15)
    hal_mem_write16(regs->r[15] + 6u, (uint16_t)(regs->r[0]));
    // 0x8c080788: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c08078a: bsr 0x8c07feda
    regs->cycles += 4;
    {
        regs->pr = 0x8c08078eu;
        // 0x8c08078c: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07fedau, regs);
        }
    }
L_8c08078e:;
    // 0x8c08078e: mov.b r0,@(3,r15)
    hal_mem_write8(regs->r[15] + 3u, (uint8_t)(regs->r[0]));
    // 0x8c080790: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c080792: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c080794: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c080796: bt 0x8c0807dc
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0807dc; }
L_8c080798:
    // block 0x8c080798 fp mode pr=? sz=?
    // 0x8c080798: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c08079a: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c08079c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c08079e: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0807a0: shll2 r6
    regs->r[6] <<= 2;
    // 0x8c0807a2: mov.l 0x8c0807d0,r0
    regs->r[0] = 0x8c12a4acu;
    // 0x8c0807a4: mov.l @(r0,r6),r6
    regs->r[6] = hal_mem_read32(regs->r[6] + regs->r[0]);
    // 0x8c0807a6: mov.b @(3,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 3u))));
    // 0x8c0807a8: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0807aa: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c0807ac: shll2 r5
    regs->r[5] <<= 2;
    // 0x8c0807ae: mov.l 0x8c0807d4,r0
    regs->r[0] = 0x8c12a470u;
    // 0x8c0807b0: mov.l @(r0,r5),r5
    regs->r[5] = hal_mem_read32(regs->r[5] + regs->r[0]);
    // 0x8c0807b2: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0807b4: mov.l 0x8c0807d8,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c0807b6: jsr @r3
    regs->cycles += 17;
    {
        regs->pr = 0x8c0807bau;
        // 0x8c0807b8: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c0807ba:;
    // 0x8c0807ba: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c0807bc: bra 0x8c080808
    regs->cycles += 3;
    {
        // 0x8c0807be: nop (delay slot)
        goto L_8c080808;
    }
L_8c0807dc:
    // block 0x8c0807dc fp mode pr=? sz=?
    // 0x8c0807dc: mov.w @(6,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 6u))));
    // 0x8c0807de: extu.w r0,r0
    regs->r[0] = regs->r[0] & 0xffffu;
    // 0x8c0807e0: tst #2,r0
    regs->t = (regs->r[0] & 2u) == 0;
    // 0x8c0807e2: bt 0x8c0807f8
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0807f8; }
L_8c0807e4:
    // block 0x8c0807e4 fp mode pr=? sz=?
    // 0x8c0807e4: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c0807e6: mov #5,r6
    regs->r[6] = (uint32_t)(5);
    // 0x8c0807e8: mov.l 0x8c08081c,r5
    regs->r[5] = 0x8c129888u;
    // 0x8c0807ea: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0807ec: mov.l 0x8c080820,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c0807ee: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c0807f2u;
        // 0x8c0807f0: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c0807f2:;
    // 0x8c0807f2: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    // 0x8c0807f4: bra 0x8c080808
    regs->cycles += 3;
    {
        // 0x8c0807f6: nop (delay slot)
        goto L_8c080808;
    }
L_8c0807f8:
    // block 0x8c0807f8 fp mode pr=? sz=?
    // 0x8c0807f8: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c0807fa: mov #10,r6
    regs->r[6] = (uint32_t)(10);
    // 0x8c0807fc: mov.l 0x8c080824,r5
    regs->r[5] = 0x8c129798u;
    // 0x8c0807fe: mov.l @(8,r15),r4
    regs->r[4] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c080800: mov.l 0x8c080820,r3
    regs->r[3] = 0x8c07f724u;
    // 0x8c080802: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c080806u;
        // 0x8c080804: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c07f724u, regs);
        }
    }
L_8c080806:;
    // 0x8c080806: mov.w r0,@(4,r15)
    hal_mem_write16(regs->r[15] + 4u, (uint16_t)(regs->r[0]));
    regs->cycles += 1;
L_8c080808:
    // block 0x8c080808 fp mode pr=? sz=?
    // 0x8c080808: mov.w @(4,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 4u))));
    // 0x8c08080a: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c08080c: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C080828: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c080828(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c080828:
    // block 0x8c080828 fp mode pr=? sz=?
    // 0x8c080828: add #-4,r15
    regs->r[15] += (uint32_t)((-4));
    // 0x8c08082a: mov.l r4,@r15
    hal_mem_write32(regs->r[15], regs->r[4]);
    // 0x8c08082c: mov.l @r15,r3
    regs->r[3] = hal_mem_read32(regs->r[15]);
    // 0x8c08082e: mov #-32,r2
    regs->r[2] = (uint32_t)((-32));
    // 0x8c080830: mov.w 0x8c080840,r0
    regs->r[0] = (uint32_t)(1184);
    // 0x8c080832: mov.l @(r0,r3),r1
    regs->r[1] = hal_mem_read32(regs->r[3] + regs->r[0]);
    // 0x8c080834: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c080836: mov.w 0x8c080840,r0
    regs->r[0] = (uint32_t)(1184);
    // 0x8c080838: mov.l r1,@(r0,r3)
    hal_mem_write32(regs->r[3] + regs->r[0], regs->r[1]);
    // 0x8c08083a: add #4,r15
    regs->r[15] += (uint32_t)(4);
    regs->cycles += 12u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0A3668: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0a3668(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0a3668:
    // block 0x8c0a3668 fp mode pr=? sz=?
    // 0x8c0a3668: add #-12,r15
    regs->r[15] += (uint32_t)((-12));
    // 0x8c0a366a: mov.l r4,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[4]);
    // 0x8c0a366c: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0a366e: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c0a3670: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a3672: mov.l r0,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[0]);
    // 0x8c0a3674: mov.l @(8,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0a3676: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a3678: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a367a: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a367c: mov.l r0,@r15
    hal_mem_write32(regs->r[15], regs->r[0]);
    // 0x8c0a367e: mov.w 0x8c0a3696,r3
    regs->r[3] = (uint32_t)(504);
    // 0x8c0a3680: mov.l @(4,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0a3682: mul.l r3,r2
    regs->macl = regs->r[2] * regs->r[3];
    // 0x8c0a3684: sts macl,r0
    regs->r[0] = regs->macl;
    // 0x8c0a3686: mov.l 0x8c0a3698,r1
    regs->r[1] = 0x8c27cbfcu;
    // 0x8c0a3688: mov.l @(r0,r1),r0
    regs->r[0] = hal_mem_read32(regs->r[1] + regs->r[0]);
    // 0x8c0a368a: add #12,r15
    regs->r[15] += (uint32_t)(12);
    regs->cycles += 20u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0A3CAC: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0a3cac(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0a3cac:
    // block 0x8c0a3cac fp mode pr=? sz=?
    // 0x8c0a3cac: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c0a3cae: add #-16,r15
    regs->r[15] += (uint32_t)((-16));
    // 0x8c0a3cb0: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0a3cb2: add #15,r3
    regs->r[3] += (uint32_t)(15);
    // 0x8c0a3cb4: mov.b r4,@r3
    hal_mem_write8(regs->r[3], (uint8_t)(regs->r[4]));
    // 0x8c0a3cb6: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a3cb8: add #14,r2
    regs->r[2] += (uint32_t)(14);
    // 0x8c0a3cba: mov.b r5,@r2
    hal_mem_write8(regs->r[2], (uint8_t)(regs->r[5]));
    // 0x8c0a3cbc: mov.b @(15,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 15u))));
    // 0x8c0a3cbe: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0a3cc0: bsr 0x8c0a3bbe
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a3cc4u;
        // 0x8c0a3cc2: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0a3bbeu, regs);
        }
    }
L_8c0a3cc4:;
    // 0x8c0a3cc4: mov.l r0,@r15
    hal_mem_write32(regs->r[15], regs->r[0]);
    // 0x8c0a3cc6: mov #1,r3
    regs->r[3] = (uint32_t)(1);
    // 0x8c0a3cc8: cmp/gt r3,r0
    regs->t = (int32_t)(regs->r[0]) > (int32_t)(regs->r[3]);
    // 0x8c0a3cca: bt 0x8c0a3cd6
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3cd6; }
L_8c0a3ccc:
    // block 0x8c0a3ccc fp mode pr=? sz=?
    // 0x8c0a3ccc: mov.w 0x8c0a3ce6,r0
    regs->r[0] = (uint32_t)(255);
    // 0x8c0a3cce: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0a3cd0: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0a3cd6:
    // block 0x8c0a3cd6 fp mode pr=? sz=?
    // 0x8c0a3cd6: mov.b @(14,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 14u))));
    // 0x8c0a3cd8: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3cda: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a3cdc: bt 0x8c0a3ce8
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3ce8; }
L_8c0a3cde:
    // block 0x8c0a3cde fp mode pr=? sz=?
    // 0x8c0a3cde: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c0a3ce0: bt 0x8c0a3d2a
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3d2a; }
L_8c0a3ce2:
    // block 0x8c0a3ce2 fp mode pr=? sz=?
    // 0x8c0a3ce2: bra 0x8c0a3d70
    regs->cycles += 2;
    {
        // 0x8c0a3ce4: nop (delay slot)
        goto L_8c0a3d70;
    }
L_8c0a3ce8:
    // block 0x8c0a3ce8 fp mode pr=? sz=?
    // 0x8c0a3ce8: mov.b @(15,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 15u))));
    // 0x8c0a3cea: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3cec: mov.w 0x8c0a3d7e,r3
    regs->r[3] = (uint32_t)(504);
    // 0x8c0a3cee: mulu.w r3,r0
    regs->macl = (regs->r[0] & 0xffffu) * (regs->r[3] & 0xffffu);
    // 0x8c0a3cf0: sts macl,r0
    regs->r[0] = regs->macl;
    // 0x8c0a3cf2: mov.l 0x8c0a3d84,r1
    regs->r[1] = 0x8c27cbceu;
    // 0x8c0a3cf4: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c0a3cf6: mov.b r0,@(13,r15)
    hal_mem_write8(regs->r[15] + 13u, (uint8_t)(regs->r[0]));
    // 0x8c0a3cf8: mov.b @(15,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 15u))));
    // 0x8c0a3cfa: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3cfc: mulu.w r3,r0
    regs->macl = (regs->r[0] & 0xffffu) * (regs->r[3] & 0xffffu);
    // 0x8c0a3cfe: sts macl,r0
    regs->r[0] = regs->macl;
    // 0x8c0a3d00: mov.l 0x8c0a3d88,r2
    regs->r[2] = 0x8c27cc0cu;
    // 0x8c0a3d02: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c0a3d04: mov.b @(13,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 13u))));
    // 0x8c0a3d06: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3d08: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c0a3d0a: mov.l @(r0,r2),r2
    regs->r[2] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c0a3d0c: mov.l r2,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[2]);
    // 0x8c0a3d0e: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0a3d10: mov.l @(16,r2),r2
    regs->r[2] = hal_mem_read32(regs->r[2] + 16u);
    // 0x8c0a3d12: mov.l r2,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[2]);
    // 0x8c0a3d14: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0a3d16: mov.w 0x8c0a3d80,r2
    regs->r[2] = (uint32_t)(1264);
    // 0x8c0a3d18: mov.b @(r0,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c0a3d1a: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3d1c: tst #128,r0
    regs->t = (regs->r[0] & 128u) == 0;
    // 0x8c0a3d1e: bf 0x8c0a3d2a
    regs->cycles += 28;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a3d2a; }
L_8c0a3d20:
    // block 0x8c0a3d20 fp mode pr=? sz=?
    // 0x8c0a3d20: mov #1,r0
    regs->r[0] = (uint32_t)(1);
    // 0x8c0a3d22: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0a3d24: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0a3d2a:
    // block 0x8c0a3d2a fp mode pr=? sz=?
    // 0x8c0a3d2a: mov.b @(15,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 15u))));
    // 0x8c0a3d2c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3d2e: mov.w 0x8c0a3d7e,r3
    regs->r[3] = (uint32_t)(504);
    // 0x8c0a3d30: mulu.w r3,r0
    regs->macl = (regs->r[0] & 0xffffu) * (regs->r[3] & 0xffffu);
    // 0x8c0a3d32: sts macl,r0
    regs->r[0] = regs->macl;
    // 0x8c0a3d34: mov.l 0x8c0a3d8c,r1
    regs->r[1] = 0x8c27cbcdu;
    // 0x8c0a3d36: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[1] + regs->r[0]))));
    // 0x8c0a3d38: mov.b r0,@(13,r15)
    hal_mem_write8(regs->r[15] + 13u, (uint8_t)(regs->r[0]));
    // 0x8c0a3d3a: mov.b @(15,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 15u))));
    // 0x8c0a3d3c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3d3e: mulu.w r3,r0
    regs->macl = (regs->r[0] & 0xffffu) * (regs->r[3] & 0xffffu);
    // 0x8c0a3d40: sts macl,r0
    regs->r[0] = regs->macl;
    // 0x8c0a3d42: mov.l 0x8c0a3d88,r2
    regs->r[2] = 0x8c27cc0cu;
    // 0x8c0a3d44: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c0a3d46: mov.b @(13,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 13u))));
    // 0x8c0a3d48: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3d4a: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c0a3d4c: mov.l @(r0,r2),r2
    regs->r[2] = hal_mem_read32(regs->r[2] + regs->r[0]);
    // 0x8c0a3d4e: mov.l r2,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[2]);
    // 0x8c0a3d50: mov.l @(8,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0a3d52: mov.l @(16,r2),r2
    regs->r[2] = hal_mem_read32(regs->r[2] + 16u);
    // 0x8c0a3d54: mov.l r2,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[2]);
    // 0x8c0a3d56: mov.l @(4,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0a3d58: mov.w 0x8c0a3d80,r2
    regs->r[2] = (uint32_t)(1264);
    // 0x8c0a3d5a: mov.b @(r0,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[2] + regs->r[0]))));
    // 0x8c0a3d5c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3d5e: tst #128,r0
    regs->t = (regs->r[0] & 128u) == 0;
    // 0x8c0a3d60: bf 0x8c0a3d6c
    regs->cycles += 28;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a3d6c; }
L_8c0a3d62:
    // block 0x8c0a3d62 fp mode pr=? sz=?
    // 0x8c0a3d62: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0a3d64: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0a3d66: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0a3d6c:
    // block 0x8c0a3d6c fp mode pr=? sz=?
    // 0x8c0a3d6c: bra 0x8c0a3d74
    regs->cycles += 2;
    {
        // 0x8c0a3d6e: nop (delay slot)
        goto L_8c0a3d74;
    }
L_8c0a3d70:
    // block 0x8c0a3d70 fp mode pr=? sz=?
    // 0x8c0a3d70: bra 0x8c0a3d74
    regs->cycles += 2;
    {
        // 0x8c0a3d72: nop (delay slot)
        goto L_8c0a3d74;
    }
L_8c0a3d74:
    // block 0x8c0a3d74 fp mode pr=? sz=?
    // 0x8c0a3d74: mov.w 0x8c0a3d82,r0
    regs->r[0] = (uint32_t)(255);
    // 0x8c0a3d76: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0a3d78: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0A3A18: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0a3a18(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0a3a18:
    // block 0x8c0a3a18 fp mode pr=? sz=?
    // 0x8c0a3a18: add #-20,r15
    regs->r[15] += (uint32_t)((-20));
    // 0x8c0a3a1a: mov.l r4,@(16,r15)
    hal_mem_write32(regs->r[15] + 16u, regs->r[4]);
    // 0x8c0a3a1c: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0a3a1e: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c0a3a20: mov.l @(16,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0a3a22: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c0a3a24: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a3a26: mov.l r0,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[0]);
    // 0x8c0a3a28: mov.l @(16,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 16u);
    // 0x8c0a3a2a: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a3a2c: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a3a2e: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a3a30: mov.l r0,@(8,r15)
    hal_mem_write32(regs->r[15] + 8u, regs->r[0]);
    // 0x8c0a3a32: mov.w 0x8c0a3a5a,r3
    regs->r[3] = (uint32_t)(504);
    // 0x8c0a3a34: mov.l @(12,r15),r2
    regs->r[2] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c0a3a36: mul.l r3,r2
    regs->macl = regs->r[2] * regs->r[3];
    // 0x8c0a3a38: sts macl,r0
    regs->r[0] = regs->macl;
    // 0x8c0a3a3a: mov.l @(8,r15),r1
    regs->r[1] = hal_mem_read32(regs->r[15] + 8u);
    // 0x8c0a3a3c: shll2 r1
    regs->r[1] <<= 2;
    // 0x8c0a3a3e: shll2 r1
    regs->r[1] <<= 2;
    // 0x8c0a3a40: shll r1
    regs->t = regs->r[1] >> 31; regs->r[1] <<= 1;
    // 0x8c0a3a42: mov.l 0x8c0a3a5c,r2
    regs->r[2] = 0x8c27cca0u;
    // 0x8c0a3a44: add r2,r0
    regs->r[0] += regs->r[2];
    // 0x8c0a3a46: add r1,r0
    regs->r[0] += regs->r[1];
    // 0x8c0a3a48: mov.w @(8,r0),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[0] + 8u))));
    // 0x8c0a3a4a: mov.w r0,@(2,r15)
    hal_mem_write16(regs->r[15] + 2u, (uint16_t)(regs->r[0]));
    // 0x8c0a3a4c: mov.w @(2,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 2u))));
    // 0x8c0a3a4e: add #20,r15
    regs->r[15] += (uint32_t)(20);
    regs->cycles += 30u;
    regs->pc = regs->pr;
    return regs->r[0];
}
/* 0x8C0BCF8C: transcribed from the generated unit by scripts/uni_transcode.py.
 * The body works on the caller's register file and hands the same pointer to the bridge, so
 * every guest call runs on the caller's registers and stack exactly like an inline call.
 * Guest memory goes through hal_mem_*. Cycles and IRQs are the runtime adapter's business. */
uint32_t uni_8c0bcf8c(UniSec4Regs *regs, const UniSec4Calls *calls)
{
L_8c0bcf8c:
    // block 0x8c0bcf8c fp mode pr=? sz=?
    // 0x8c0bcf8c: sts.l pr,@-r15
    regs->r[15] -= 4; hal_mem_write32(regs->r[15], regs->pr);
    // 0x8c0bcf8e: add #-16,r15
    regs->r[15] += (uint32_t)((-16));
    // 0x8c0bcf90: mov.l r4,@(12,r15)
    hal_mem_write32(regs->r[15] + 12u, regs->r[4]);
    // 0x8c0bcf92: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0bcf94: add #10,r2
    regs->r[2] += (uint32_t)(10);
    // 0x8c0bcf96: mov.w r5,@r2
    hal_mem_write16(regs->r[2], (uint16_t)(regs->r[5]));
    // 0x8c0bcf98: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0bcf9a: add #9,r3
    regs->r[3] += (uint32_t)(9);
    // 0x8c0bcf9c: mov.b r6,@r3
    hal_mem_write8(regs->r[3], (uint8_t)(regs->r[6]));
    // 0x8c0bcf9e: mov #1,r5
    regs->r[5] = (uint32_t)(1);
    // 0x8c0bcfa0: mov.w @(10,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[15] + 10u))));
    // 0x8c0bcfa2: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0bcfa4: bsr 0x8c0bcf20
    regs->cycles += 14;
    {
        regs->pr = 0x8c0bcfa8u;
        // 0x8c0bcfa6: nop (delay slot)
        {
            regs->r[0] = calls->invoke_regs(calls->context, 0x8c0bcf20u, regs);
        }
    }
L_8c0bcfa8:;
    // 0x8c0bcfa8: mov.l r0,@(4,r15)
    hal_mem_write32(regs->r[15] + 4u, regs->r[0]);
    // 0x8c0bcfaa: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0bcfac: bt 0x8c0bcfda
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c0bcfda; }
L_8c0bcfae:
    // block 0x8c0bcfae fp mode pr=? sz=?
    // 0x8c0bcfae: mov.b @(9,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(hal_mem_read8(regs->r[15] + 9u))));
    // 0x8c0bcfb0: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0bcfb2: shll r0
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    // 0x8c0bcfb4: mov.l @(4,r15),r3
    regs->r[3] = hal_mem_read32(regs->r[15] + 4u);
    // 0x8c0bcfb6: mov.w @(r0,r3),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(hal_mem_read16(regs->r[3] + regs->r[0]))));
    // 0x8c0bcfb8: mov.w r2,@r15
    hal_mem_write16(regs->r[15], (uint16_t)(regs->r[2]));
    // 0x8c0bcfba: mov.w 0x8c0bcfe4,r1
    regs->r[1] = (uint32_t)(256);
    // 0x8c0bcfbc: mov.l @(12,r15),r0
    regs->r[0] = hal_mem_read32(regs->r[15] + 12u);
    // 0x8c0bcfbe: tst r1,r0
    regs->t = (regs->r[0] & regs->r[1]) == 0;
    // 0x8c0bcfc0: bt 0x8c0bcfd0
    regs->cycles += 10;
    if (regs->t) { regs->cycles += 1; goto L_8c0bcfd0; }
L_8c0bcfc2:
    // block 0x8c0bcfc2 fp mode pr=? sz=?
    // 0x8c0bcfc2: extu.w r2,r0
    regs->r[0] = regs->r[2] & 0xffffu;
    // 0x8c0bcfc4: shlr8 r0
    regs->r[0] >>= 8;
    // 0x8c0bcfc6: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0bcfc8: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0bcfca: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 7u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0bcfd0:
    // block 0x8c0bcfd0 fp mode pr=? sz=?
    // 0x8c0bcfd0: extu.b r2,r0
    regs->r[0] = regs->r[2] & 0xffu;
    // 0x8c0bcfd2: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0bcfd4: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0bcfda:
    // block 0x8c0bcfda fp mode pr=? sz=?
    // 0x8c0bcfda: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0bcfdc: add #16,r15
    regs->r[15] += (uint32_t)(16);
    // 0x8c0bcfde: lds.l @r15+,pr
    regs->pr = hal_mem_read32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 5u;
    regs->pc = regs->pr;
    return regs->r[0];
}
