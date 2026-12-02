#ifndef UNI_A029_EVENT_OPS_H
#define UNI_A029_EVENT_OPS_H
#include "uni.h"
#include <math.h>
#include <string.h>
typedef char EventFloat32Check[sizeof(float)==4 ? 1 : -1];
typedef char EventDouble64Check[sizeof(double)==8 ? 1 : -1];

/* Register-bit operations used by the event dispatcher transcription. These
 * implement the current runtime contract, not independent FPSCR/hardware proof.
 * Pair memory operations deliberately use plain, not tagged/fast, accesses. */
#define FPSCR_PR (1u<<19)
#define FPSCR_SZ (1u<<20)
static float event_fr(const UniExtraFpuRegs *fpu,unsigned n) {
    float value;memcpy(&value,&fpu->fr[n],4);return value;
}
static void event_set_fr(UniExtraFpuRegs *fpu,unsigned n,float value) {
    memcpy(&fpu->fr[n],&value,4);
}
static uint32_t event_f2u(float value) {
    uint32_t bits;memcpy(&bits,&value,4);return bits;
}
static float event_u2f(uint32_t bits) {
    float value;memcpy(&value,&bits,4);return value;
}
static double event_get_dr(const UniExtraFpuRegs *fpu,unsigned n) {
    const uint64_t bits=((uint64_t)fpu->fr[n]<<32)|fpu->fr[n+1u];
    double value;memcpy(&value,&bits,8);return value;
}
static void event_set_dr(UniExtraFpuRegs *fpu,unsigned n,double value) {
    uint64_t bits;memcpy(&bits,&value,8);fpu->fr[n]=(uint32_t)(bits>>32);fpu->fr[n+1u]=(uint32_t)bits;
}
static uint64_t event_pair_store(const UniExtraFpuRegs *fpu,unsigned field) {
    const uint32_t *bank=(field&1u)?fpu->xf:fpu->fr;const unsigned n=field&~1u;
    return ((uint64_t)bank[n]<<32)|bank[n+1u];
}
static void event_pair_load(UniExtraFpuRegs *fpu,unsigned field,uint64_t value) {
    uint32_t *bank=(field&1u)?fpu->xf:fpu->fr;const unsigned n=field&~1u;
    bank[n]=(uint32_t)(value>>32);bank[n+1u]=(uint32_t)value;
}
static uint64_t event_read_pair(const UniExtraMemory *memory,uint32_t address) {
    const uint32_t high=memory->read_plain(memory->context,address,32u);
    const uint32_t low=memory->read_plain(memory->context,address+4u,32u);
    return ((uint64_t)high<<32)|low;
}
static void event_write_pair(const UniExtraMemory *memory,uint32_t address,uint64_t value) {
    memory->write32_plain(memory->context,address,(uint32_t)(value>>32));
    memory->write32_plain(memory->context,address+4u,(uint32_t)value);
}
static uint32_t event_ftrc(double value) {
    if(value!=value || value<=-2147483648.0) return 0x80000000u;
    if(value>=2147483648.0) return 0x7fffffffu;
    return (uint32_t)(int32_t)value;
}
static uint32_t event_shad(uint32_t value,uint32_t count) {
    if(!(count&0x80000000u)) return value<<(count&31u);
    {
        const unsigned n=((~count)&31u)+1u;
        const uint32_t sign=(value&0x80000000u)?0xffffffffu:0u;
        if(n==32u) return sign;
        return (value>>n)|(sign<<(32u-n));
    }
}
static uint32_t event_addc(UniSec4Regs *regs,uint32_t a,uint32_t b) {
    const uint32_t partial=a+b,result=partial+regs->t;
    regs->t=(partial<a)||(result<partial);return result;
}
#endif
