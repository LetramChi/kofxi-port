#include "uni.h"
#include <stdlib.h>
#include <string.h>

#define R32(pc,a) memory->read(memory->context,(pc),(a),32u)
#define S8(pc,a) ((uint32_t)(int32_t)(int8_t)memory->read(memory->context,(pc),(a),8u))
#define S16(pc,a) ((uint32_t)(int32_t)(int16_t)memory->read(memory->context,(pc),(a),16u))
#define W8(pc,a,v) memory->write(memory->context,(pc),(a),(uint8_t)(v),8u)
#define W16(pc,a,v) memory->write(memory->context,(pc),(a),(uint16_t)(v),16u)
#define W32(pc,a,v) memory->write(memory->context,(pc),(a),(v),32u)
#define CALL(site,target,ret) do {regs->pr=(ret);regs->pc=(site); \
    calls->invoke(calls->context,(target),fpu);} while(0)

/* Match the current runtime's FLOAT and FABS register effects, including PR=1
 * rounding an odd register to its DR pair. This is not hardware validation of
 * a PR=1 encoding that names FR3; both runtime references use this convention. */
static void motion_float_abs(UniExtraFpuRegs *fpu,unsigned n)
{
    if(fpu->fpscr & (1u<<19)) {
        const double value=(double)(int32_t)fpu->fpul;
        uint64_t bits;memcpy(&bits,&value,sizeof(bits));
        fpu->fr[n & ~1u]=(uint32_t)(bits>>32);fpu->fr[(n & ~1u)+1u]=(uint32_t)bits;
    } else {
        const float value=(float)(int32_t)fpu->fpul;
        memcpy(&fpu->fr[n],&value,sizeof(value));
    }
    fpu->fr[n]&=0x7fffffffu;
}
static uint32_t motion_magnitude_greater(const UniExtraFpuRegs *fpu)
{
    float left,right;
    /* Both operands become DR2 in the current PR=1 runtime. Do not silently
     * replace this by an intended double comparison of two magnitudes. */
    if(fpu->fpscr & (1u<<19)) return 0u;
    memcpy(&left,&fpu->fr[2],sizeof(left));memcpy(&right,&fpu->fr[3],sizeof(right));
    return left>right;
}

/* 0x8C0844FC | uni_a029_0844fc_regs | lifted
 * Entry-only coordinator; descriptor is spilled as a byte, then sign-extended.
 * Retain every frame/actor reread and the nonconstant r0 return. */
uint32_t uni_a029_0844fc_regs(UniExtraFpuRegs *fpu,const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs=&fpu->integer;
    if(!calls || !calls->invoke || !memory || !memory->read || !memory->write) abort();
    if(calls->poll) calls->poll(calls->context,0x8c0844fcu,fpu);
    regs->r[15]-=4u;W32(0x8c0844fcu,regs->r[15],regs->pr);regs->r[15]-=16u;
    W32(0x8c084500u,regs->r[15]+12u,regs->r[4]);W32(0x8c084502u,regs->r[15]+8u,regs->r[5]);
    regs->r[2]=regs->r[15];regs->r[2]+=7u;W8(0x8c084508u,regs->r[2],regs->r[6]);
    regs->r[0]=R32(0x8c08450au,regs->r[15]+12u);regs->r[3]=R32(0x8c08450cu,regs->r[15]+12u);
    regs->r[2]=S16(0x8c08450eu,regs->r[3]);regs->r[3]=10u;regs->r[3]+=regs->r[0];
    W16(0x8c084514u,regs->r[3],regs->r[2]);regs->r[1]=R32(0x8c084516u,regs->r[15]+12u);
    regs->r[0]=R32(0x8c084518u,regs->r[15]+12u);regs->r[0]=S16(0x8c08451au,regs->r[0]+2u);
    W16(0x8c08451cu,regs->r[1]+12u,regs->r[0]);regs->r[3]=R32(0x8c08451eu,regs->r[15]+8u);
    regs->r[2]=0x92400u;regs->r[1]=R32(0x8c084522u,regs->r[3]+8u);
    regs->t=(regs->r[1]&regs->r[2])==0;regs->cycles+=22u;
    if(!regs->t) {regs->cycles+=1u;goto L_084534;}
    regs->r[0]=S8(0x8c084528u,regs->r[15]+7u);regs->r[6]=regs->r[0];
    regs->r[5]=R32(0x8c08452cu,regs->r[15]+8u);regs->r[4]=R32(0x8c08452eu,regs->r[15]+12u);
    regs->cycles+=6u;CALL(0x8c084530u,0x8c084142u,0x8c084534u);
L_084534:
    regs->r[2]=R32(0x8c084534u,regs->r[15]+12u);regs->r[0]=R32(0x8c084536u,regs->r[15]+12u);
    regs->r[0]=S16(0x8c084538u,regs->r[0]);W16(0x8c08453au,regs->r[2]+14u,regs->r[0]);
    regs->r[3]=R32(0x8c08453cu,regs->r[15]+12u);regs->r[0]=R32(0x8c08453eu,regs->r[15]+12u);
    regs->r[0]=S16(0x8c084540u,regs->r[0]+2u);W16(0x8c084542u,regs->r[3]+16u,regs->r[0]);
    regs->r[0]=R32(0x8c084544u,regs->r[15]+12u);regs->r[1]=48u;
    regs->r[0]=S8(0x8c084548u,regs->r[1]+regs->r[0]);regs->r[0]&=255u;
    regs->t=(regs->r[0]&3u)==0;regs->cycles+=14u;
    if(regs->t) {regs->cycles+=1u;goto L_08455a;}
    regs->r[2]=R32(0x8c084550u,regs->r[15]+12u);regs->r[3]=R32(0x8c084552u,regs->r[15]+12u);
    regs->r[3]=S16(0x8c084554u,regs->r[3]);regs->r[0]=60u;
    W16(0x8c084558u,regs->r[2]+regs->r[0],regs->r[3]);regs->cycles+=5u;
L_08455a:
    regs->r[0]=R32(0x8c08455au,regs->r[15]+12u);regs->r[1]=49u;
    regs->r[0]=S8(0x8c08455eu,regs->r[1]+regs->r[0]);regs->r[0]&=255u;
    regs->t=(regs->r[0]&3u)==0;regs->cycles+=6u;
    if(regs->t) {regs->cycles+=1u;goto L_08457a;}
    regs->r[2]=R32(0x8c084566u,regs->r[15]+12u);regs->cycles+=3u;
    regs->r[3]=R32(0x8c084570u,regs->r[15]+12u);regs->r[0]=S16(0x8c084572u,regs->r[3]+2u);
    regs->r[3]=62u;regs->r[3]+=regs->r[2];W16(0x8c084578u,regs->r[3],regs->r[0]);regs->cycles+=5u;
L_08457a:
    regs->r[0]=R32(0x8c08457au,regs->r[15]+8u);regs->r[1]=31u;
    regs->r[0]=S8(0x8c08457eu,regs->r[1]+regs->r[0]);regs->r[0]&=255u;
    regs->t=(regs->r[0]&128u)==0;regs->cycles+=6u;
    if(!regs->t) {regs->cycles+=1u;goto L_08458e;}
    regs->r[2]=R32(0x8c084586u,regs->r[15]+12u);regs->r[0]=R32(0x8c084588u,regs->r[15]+12u);
    regs->r[0]=S16(0x8c08458au,regs->r[0]);W16(0x8c08458cu,regs->r[2]+18u,regs->r[0]);regs->cycles+=4u;
L_08458e:
    regs->r[0]=R32(0x8c08458eu,regs->r[15]+8u);regs->r[1]=31u;
    regs->r[0]=S8(0x8c084592u,regs->r[1]+regs->r[0]);regs->r[0]&=255u;
    regs->t=(regs->r[0]&64u)==0;regs->cycles+=6u;
    if(!regs->t) {regs->cycles+=1u;goto L_0845a2;}
    regs->r[2]=R32(0x8c08459au,regs->r[15]+12u);regs->r[0]=R32(0x8c08459cu,regs->r[15]+12u);
    regs->r[0]=S16(0x8c08459eu,regs->r[0]+2u);W16(0x8c0845a0u,regs->r[2]+20u,regs->r[0]);regs->cycles+=4u;
L_0845a2:
    regs->r[15]+=16u;regs->pr=R32(0x8c0845a4u,regs->r[15]);regs->r[15]+=4u;
    regs->cycles+=4u;regs->pc=regs->pr;return regs->r[0];
}

/* 0x8C084142 | uni_a029_084142_regs | lifted
 * Fixed-point movement, fractional remainders and optional spring limits.
 * The two axes keep separate instruction-PC paths; no cache of actor or frame
 * values across writes/callees. The 0840FA leaf is an explicit register call. */
uint32_t uni_a029_084142_regs(UniExtraFpuRegs *fpu,const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs=&fpu->integer;
    if(!calls || !calls->invoke || !memory || !memory->read || !memory->write) abort();
    if(calls->poll) calls->poll(calls->context,0x8c084142u,fpu);
    regs->r[15]-=4u;W32(0x8c084142u,regs->r[15],regs->r[8]);
    regs->r[15]-=4u;W32(0x8c084144u,regs->r[15],regs->pr);regs->r[15]-=20u;
    W32(0x8c084148u,regs->r[15]+16u,regs->r[4]);W32(0x8c08414au,regs->r[15]+12u,regs->r[5]);
    regs->r[2]=regs->r[15];regs->r[2]+=11u;W8(0x8c084150u,regs->r[2],regs->r[6]);
    regs->r[2]=regs->r[15];regs->r[2]+=11u;regs->r[0]=S8(0x8c084156u,regs->r[2]);regs->r[0]&=3u;
    W8(0x8c08415au,regs->r[15]+3u,regs->r[0]);regs->r[0]=S8(0x8c08415cu,regs->r[15]+11u);
    regs->r[0]&=255u;regs->r[0]>>=2;regs->r[0]>>=2;regs->r[0]>>=2;regs->r[0]&=3u;
    regs->r[2]=regs->r[0];regs->r[0]=S8(0x8c08416au,regs->r[15]+3u);regs->r[0]^=regs->r[2];
    W8(0x8c08416eu,regs->r[15]+3u,regs->r[0]);regs->r[0]=R32(0x8c084170u,regs->r[15]+16u);
    regs->r[1]=48u;regs->r[0]=S8(0x8c084174u,regs->r[1]+regs->r[0]);regs->r[0]&=255u;
    regs->t=(regs->r[0]&16u)==0;regs->cycles+=29u;
    if(regs->t) {regs->cycles+=1u;goto L_084238;}
    regs->r[2]=R32(0x8c08417cu,regs->r[15]+16u);regs->r[3]=S16(0x8c08417eu,regs->r[2]);regs->r[3]<<=16;
    W32(0x8c084182u,regs->r[15]+4u,regs->r[3]);regs->r[2]=R32(0x8c084184u,regs->r[15]+16u);
    regs->r[0]=72u;regs->r[3]=R32(0x8c084188u,regs->r[2]+regs->r[0]);regs->r[2]=R32(0x8c08418au,regs->r[15]+4u);
    regs->r[2]+=regs->r[3];W32(0x8c08418eu,regs->r[15]+4u,regs->r[2]);regs->r[3]=R32(0x8c084190u,regs->r[15]+16u);
    regs->r[0]=88u;regs->r[2]=S16(0x8c084194u,regs->r[3]+regs->r[0]);regs->t=(int32_t)regs->r[2]>=0;regs->cycles+=15u;
    if(regs->t) {regs->cycles+=1u;goto L_0841a2;}
    regs->r[0]=0xffffffffu;W8(0x8c08419cu,regs->r[15]+2u,regs->r[0]);regs->cycles+=4u;goto L_0841a6;
L_0841a2:
    regs->r[0]=1u;W8(0x8c0841a4u,regs->r[15]+2u,regs->r[0]);regs->cycles+=2u;
L_0841a6:
    regs->r[0]=S8(0x8c0841a6u,regs->r[15]+3u);regs->r[0]&=255u;regs->t=(regs->r[0]&2u)==0;regs->cycles+=4u;
    if(regs->t) {regs->cycles+=1u;goto L_0841c4;}
    regs->r[2]=R32(0x8c0841aeu,regs->r[15]+16u);regs->r[0]=S8(0x8c0841b0u,regs->r[15]+2u);
    regs->r[3]=R32(0x8c0841b2u,regs->r[2]+24u);regs->macl=regs->r[3]*regs->r[0];regs->r[0]=regs->macl;
    regs->t=regs->r[0]>>31;regs->r[0]<<=1;regs->r[2]=R32(0x8c0841bau,regs->r[15]+4u);
    regs->r[2]+=regs->r[0];W32(0x8c0841beu,regs->r[15]+4u,regs->r[2]);regs->cycles+=11u;goto L_0841d6;
L_0841c4:
    regs->r[3]=R32(0x8c0841c4u,regs->r[15]+16u);regs->r[0]=S8(0x8c0841c6u,regs->r[15]+2u);
    regs->r[3]=R32(0x8c0841c8u,regs->r[3]+24u);regs->macl=regs->r[3]*regs->r[0];regs->r[0]=regs->macl;
    regs->t=regs->r[0]>>31;regs->r[0]<<=1;regs->r[2]=R32(0x8c0841d0u,regs->r[15]+4u);
    regs->r[2]-=regs->r[0];W32(0x8c0841d4u,regs->r[15]+4u,regs->r[2]);regs->cycles+=9u;
L_0841d6:
    regs->r[3]=R32(0x8c0841d6u,regs->r[15]+16u);regs->r[0]=92u;regs->r[3]+=regs->r[0];
    regs->r[2]=R32(0x8c0841dcu,regs->r[15]+16u);regs->r[0]=S8(0x8c0841deu,regs->r[15]+2u);
    regs->r[2]=R32(0x8c0841e0u,regs->r[2]+24u);regs->macl=regs->r[2]*regs->r[0];regs->r[0]=regs->macl;
    regs->r[2]=R32(0x8c0841e6u,regs->r[3]);regs->r[2]+=regs->r[0];W32(0x8c0841eau,regs->r[3],regs->r[2]);
    regs->r[3]=R32(0x8c0841ecu,regs->r[15]+16u);regs->r[0]=88u;regs->r[3]=S16(0x8c0841f0u,regs->r[3]+regs->r[0]);
    fpu->fpul=regs->r[3];motion_float_abs(fpu,3u);regs->r[3]=R32(0x8c0841f8u,regs->r[15]+16u);
    regs->r[0]=92u;regs->r[3]=R32(0x8c0841fcu,regs->r[3]+regs->r[0]);regs->t=(int32_t)regs->r[3]>=0;regs->cycles+=22u;
    if(regs->t) {regs->cycles+=1u;goto L_084206;}
    regs->r[2]=0xffffu;regs->r[3]+=regs->r[2];regs->cycles+=2u;
L_084206:
    regs->r[3]>>=16;regs->r[3]=(uint32_t)(int32_t)(int16_t)regs->r[3];fpu->fpul=regs->r[3];
    motion_float_abs(fpu,2u);regs->t=motion_magnitude_greater(fpu);regs->cycles+=7u;
    if(!regs->t) {regs->cycles+=1u;goto L_084222;}
    regs->r[2]=R32(0x8c084214u,regs->r[15]+16u);regs->r[3]=R32(0x8c084216u,regs->r[15]+16u);
    regs->r[0]=88u;regs->r[1]=S16(0x8c08421au,regs->r[3]+regs->r[0]);regs->r[1]=0u-regs->r[1];
    regs->r[0]=88u;W16(0x8c084220u,regs->r[2]+regs->r[0],regs->r[1]);regs->cycles+=7u;
L_084222:
    regs->r[3]=R32(0x8c084222u,regs->r[15]+16u);regs->r[2]=R32(0x8c084224u,regs->r[15]+16u);
    regs->r[2]=R32(0x8c084226u,regs->r[2]+32u);regs->r[1]=R32(0x8c084228u,regs->r[3]+24u);
    regs->r[1]+=regs->r[2];W32(0x8c08422cu,regs->r[3]+24u,regs->r[1]);regs->cycles+=8u;goto L_0842da;
L_084238:
    regs->r[0]=S8(0x8c084238u,regs->r[15]+3u);regs->r[0]&=255u;regs->t=(regs->r[0]&2u)==0;regs->cycles+=4u;
    if(regs->t) {regs->cycles+=1u;goto L_084252;}
    regs->r[2]=R32(0x8c084240u,regs->r[15]+16u);regs->r[3]=R32(0x8c084242u,regs->r[15]+16u);
    regs->r[3]=R32(0x8c084244u,regs->r[3]+40u);regs->t=regs->r[3]>>31;regs->r[3]<<=1;
    regs->r[0]=S16(0x8c084248u,regs->r[2]);regs->r[0]+=regs->r[3];W16(0x8c08424cu,regs->r[2],regs->r[0]);
    regs->cycles+=9u;goto L_084260;
L_084252:
    regs->r[2]=R32(0x8c084252u,regs->r[15]+16u);regs->r[3]=R32(0x8c084254u,regs->r[15]+16u);
    regs->r[3]=R32(0x8c084256u,regs->r[3]+40u);regs->t=regs->r[3]>>31;regs->r[3]<<=1;
    regs->r[0]=S16(0x8c08425au,regs->r[2]);regs->r[0]-=regs->r[3];W16(0x8c08425eu,regs->r[2],regs->r[0]);regs->cycles+=7u;
L_084260:
    regs->r[3]=R32(0x8c084260u,regs->r[15]+16u);regs->r[2]=0u;W32(0x8c084264u,regs->r[3]+40u,regs->r[2]);
    regs->r[3]=R32(0x8c084266u,regs->r[15]+16u);regs->r[2]=S16(0x8c084268u,regs->r[3]);regs->r[2]<<=16;
    W32(0x8c08426cu,regs->r[15]+4u,regs->r[2]);regs->r[3]=R32(0x8c08426eu,regs->r[15]+16u);
    regs->r[0]=72u;regs->r[3]=R32(0x8c084272u,regs->r[3]+regs->r[0]);regs->r[2]=R32(0x8c084274u,regs->r[15]+4u);
    regs->r[2]+=regs->r[3];W32(0x8c084278u,regs->r[15]+4u,regs->r[2]);regs->r[0]=S8(0x8c08427au,regs->r[15]+3u);
    regs->r[0]&=255u;regs->t=(regs->r[0]&2u)==0;regs->cycles+=17u;
    if(regs->t) {regs->cycles+=1u;goto L_084292;}
    regs->r[1]=R32(0x8c084282u,regs->r[15]+16u);regs->r[3]=R32(0x8c084284u,regs->r[1]+24u);
    regs->t=regs->r[3]>>31;regs->r[3]<<=1;regs->r[2]=R32(0x8c084288u,regs->r[15]+4u);
    regs->r[2]+=regs->r[3];W32(0x8c08428cu,regs->r[15]+4u,regs->r[2]);regs->cycles+=8u;goto L_08429e;
L_084292:
    regs->r[1]=R32(0x8c084292u,regs->r[15]+16u);regs->r[3]=R32(0x8c084294u,regs->r[1]+24u);
    regs->t=regs->r[3]>>31;regs->r[3]<<=1;regs->r[2]=R32(0x8c084298u,regs->r[15]+4u);
    regs->r[2]-=regs->r[3];W32(0x8c08429cu,regs->r[15]+4u,regs->r[2]);regs->cycles+=6u;
L_08429e:
    regs->r[0]=R32(0x8c08429eu,regs->r[15]+16u);regs->r[1]=48u;
    regs->r[0]=S8(0x8c0842a2u,regs->r[1]+regs->r[0]);regs->r[0]&=255u;regs->t=(regs->r[0]&2u)==0;regs->cycles+=6u;
    if(regs->t) {regs->cycles+=1u;goto L_0842c2;}
    regs->r[2]=R32(0x8c0842aau,regs->r[15]+16u);regs->r[8]=regs->r[2];regs->r[8]+=24u;
    regs->r[5]=R32(0x8c0842b0u,regs->r[15]+16u);regs->r[5]=R32(0x8c0842b2u,regs->r[5]+52u);
    regs->r[4]=R32(0x8c0842b4u,regs->r[15]+16u);regs->r[4]=R32(0x8c0842b6u,regs->r[4]+24u);
    regs->cycles+=9u;CALL(0x8c0842b8u,0x8c0840fau,0x8c0842bcu);
    W32(0x8c0842bcu,regs->r[8],regs->r[0]);regs->cycles+=3u;goto L_0842da;
L_0842c2:
    regs->r[0]=R32(0x8c0842c2u,regs->r[15]+16u);regs->r[2]=48u;
    regs->r[0]=S8(0x8c0842c6u,regs->r[2]+regs->r[0]);regs->r[0]&=255u;regs->t=(regs->r[0]&1u)==0;regs->cycles+=6u;
    if(regs->t) {regs->cycles+=1u;goto L_0842da;}
    regs->r[3]=R32(0x8c0842ceu,regs->r[15]+16u);regs->r[0]=R32(0x8c0842d0u,regs->r[15]+16u);
    regs->r[0]=R32(0x8c0842d2u,regs->r[0]+32u);regs->r[1]=R32(0x8c0842d4u,regs->r[3]+24u);
    regs->r[1]+=regs->r[0];W32(0x8c0842d8u,regs->r[3]+24u,regs->r[1]);regs->cycles+=6u;
L_0842da:
    regs->r[3]=R32(0x8c0842dau,regs->r[15]+16u);regs->r[2]=0u;regs->r[0]=80u;
    W32(0x8c0842e0u,regs->r[3]+regs->r[0],regs->r[2]);regs->r[3]=R32(0x8c0842e2u,regs->r[15]+16u);
    regs->r[2]=R32(0x8c0842e4u,regs->r[15]+4u);regs->r[1]=0xffffu;regs->t=(int32_t)regs->r[2]>=0;regs->cycles+=9u;
    if(!regs->t) {regs->cycles+=1u;goto L_0842f2;}
    regs->r[2]&=regs->r[1];regs->cycles+=3u;goto L_0842fc;
L_0842f2:
    regs->r[2]=~regs->r[2];regs->r[2]+=1u;regs->r[2]&=regs->r[1];regs->r[2]=~regs->r[2];regs->r[2]+=1u;regs->cycles+=5u;
L_0842fc:
    regs->r[0]=72u;W32(0x8c0842feu,regs->r[3]+regs->r[0],regs->r[2]);regs->r[3]=R32(0x8c084300u,regs->r[15]+16u);
    regs->r[2]=R32(0x8c084302u,regs->r[15]+4u);regs->t=(int32_t)regs->r[2]>=0;regs->cycles+=6u;
    if(regs->t) {regs->cycles+=1u;goto L_08430c;}
    regs->r[1]=0xffffu;regs->r[2]+=regs->r[1];regs->cycles+=2u;
L_08430c:
    regs->r[2]>>=16;regs->r[2]=(uint32_t)(int32_t)(int16_t)regs->r[2];W16(0x8c084310u,regs->r[3],regs->r[2]);
    regs->r[0]=R32(0x8c084312u,regs->r[15]+16u);regs->r[1]=49u;
    regs->r[0]=S8(0x8c084316u,regs->r[1]+regs->r[0]);regs->r[0]&=255u;regs->t=(regs->r[0]&16u)==0;regs->cycles+=9u;
    if(regs->t) {regs->cycles+=1u;goto L_0843dc;}
    regs->r[2]=R32(0x8c08431eu,regs->r[15]+16u);regs->r[0]=S16(0x8c084320u,regs->r[2]+2u);regs->r[0]<<=16;
    W32(0x8c084324u,regs->r[15]+4u,regs->r[0]);regs->r[3]=R32(0x8c084326u,regs->r[15]+16u);
    regs->r[0]=76u;regs->r[3]=R32(0x8c08432au,regs->r[3]+regs->r[0]);regs->r[2]=R32(0x8c08432cu,regs->r[15]+4u);
    regs->r[2]+=regs->r[3];W32(0x8c084330u,regs->r[15]+4u,regs->r[2]);regs->r[3]=R32(0x8c084332u,regs->r[15]+16u);
    regs->r[0]=90u;regs->r[2]=S16(0x8c084336u,regs->r[3]+regs->r[0]);regs->t=(int32_t)regs->r[2]>=0;regs->cycles+=15u;
    if(regs->t) {regs->cycles+=1u;goto L_084348;}
    regs->r[0]=0xffffffffu;W8(0x8c08433eu,regs->r[15]+2u,regs->r[0]);regs->cycles+=4u;goto L_08434c;
L_084348:
    regs->r[0]=1u;W8(0x8c08434au,regs->r[15]+2u,regs->r[0]);regs->cycles+=2u;
L_08434c:
    regs->r[0]=S8(0x8c08434cu,regs->r[15]+3u);regs->r[0]&=255u;regs->t=(regs->r[0]&1u)==0;regs->cycles+=4u;
    if(regs->t) {regs->cycles+=1u;goto L_08436a;}
    regs->r[2]=R32(0x8c084354u,regs->r[15]+16u);regs->r[0]=S8(0x8c084356u,regs->r[15]+2u);
    regs->r[3]=R32(0x8c084358u,regs->r[2]+28u);regs->macl=regs->r[3]*regs->r[0];regs->r[0]=regs->macl;
    regs->t=regs->r[0]>>31;regs->r[0]<<=1;regs->r[2]=R32(0x8c084360u,regs->r[15]+4u);
    regs->r[2]+=regs->r[0];W32(0x8c084364u,regs->r[15]+4u,regs->r[2]);regs->cycles+=11u;goto L_08437c;
L_08436a:
    regs->r[3]=R32(0x8c08436au,regs->r[15]+16u);regs->r[0]=S8(0x8c08436cu,regs->r[15]+2u);
    regs->r[3]=R32(0x8c08436eu,regs->r[3]+28u);regs->macl=regs->r[3]*regs->r[0];regs->r[0]=regs->macl;
    regs->t=regs->r[0]>>31;regs->r[0]<<=1;regs->r[2]=R32(0x8c084376u,regs->r[15]+4u);
    regs->r[2]-=regs->r[0];W32(0x8c08437au,regs->r[15]+4u,regs->r[2]);regs->cycles+=9u;
L_08437c:
    regs->r[3]=R32(0x8c08437cu,regs->r[15]+16u);regs->r[0]=96u;regs->r[3]+=regs->r[0];
    regs->r[2]=R32(0x8c084382u,regs->r[15]+16u);regs->r[0]=S8(0x8c084384u,regs->r[15]+2u);
    regs->r[2]=R32(0x8c084386u,regs->r[2]+28u);regs->macl=regs->r[2]*regs->r[0];regs->r[0]=regs->macl;
    regs->r[2]=R32(0x8c08438cu,regs->r[3]);regs->r[2]+=regs->r[0];W32(0x8c084390u,regs->r[3],regs->r[2]);
    regs->r[3]=R32(0x8c084392u,regs->r[15]+16u);regs->r[0]=90u;regs->r[3]=S16(0x8c084396u,regs->r[3]+regs->r[0]);
    fpu->fpul=regs->r[3];motion_float_abs(fpu,3u);regs->r[3]=R32(0x8c08439eu,regs->r[15]+16u);
    regs->r[0]=96u;regs->r[3]=R32(0x8c0843a2u,regs->r[3]+regs->r[0]);regs->t=(int32_t)regs->r[3]>=0;regs->cycles+=22u;
    if(regs->t) {regs->cycles+=1u;goto L_0843ac;}
    regs->r[2]=0xffffu;regs->r[3]+=regs->r[2];regs->cycles+=2u;
L_0843ac:
    regs->r[3]>>=16;regs->r[3]=(uint32_t)(int32_t)(int16_t)regs->r[3];fpu->fpul=regs->r[3];
    motion_float_abs(fpu,2u);regs->t=motion_magnitude_greater(fpu);regs->cycles+=7u;
    if(!regs->t) {regs->cycles+=1u;goto L_0843c8;}
    regs->r[2]=R32(0x8c0843bau,regs->r[15]+16u);regs->r[3]=R32(0x8c0843bcu,regs->r[15]+16u);
    regs->r[0]=90u;regs->r[1]=S16(0x8c0843c0u,regs->r[3]+regs->r[0]);regs->r[1]=0u-regs->r[1];
    regs->r[0]=90u;W16(0x8c0843c6u,regs->r[2]+regs->r[0],regs->r[1]);regs->cycles+=7u;
L_0843c8:
    regs->r[3]=R32(0x8c0843c8u,regs->r[15]+16u);regs->r[2]=R32(0x8c0843cau,regs->r[15]+16u);
    regs->r[2]=R32(0x8c0843ccu,regs->r[2]+36u);regs->r[1]=R32(0x8c0843ceu,regs->r[3]+28u);
    regs->r[1]+=regs->r[2];W32(0x8c0843d2u,regs->r[3]+28u,regs->r[1]);regs->cycles+=8u;goto L_08447e;
L_0843dc:
    regs->r[0]=S8(0x8c0843dcu,regs->r[15]+3u);regs->r[0]&=255u;regs->t=(regs->r[0]&1u)==0;regs->cycles+=4u;
    if(regs->t) {regs->cycles+=1u;goto L_0843f6;}
    regs->r[2]=R32(0x8c0843e4u,regs->r[15]+16u);regs->r[3]=R32(0x8c0843e6u,regs->r[15]+16u);
    regs->r[3]=R32(0x8c0843e8u,regs->r[3]+44u);regs->t=regs->r[3]>>31;regs->r[3]<<=1;
    regs->r[0]=S16(0x8c0843ecu,regs->r[2]+2u);regs->r[0]+=regs->r[3];W16(0x8c0843f0u,regs->r[2]+2u,regs->r[0]);
    regs->cycles+=9u;goto L_084404;
L_0843f6:
    regs->r[2]=R32(0x8c0843f6u,regs->r[15]+16u);regs->r[3]=R32(0x8c0843f8u,regs->r[15]+16u);
    regs->r[3]=R32(0x8c0843fau,regs->r[3]+44u);regs->t=regs->r[3]>>31;regs->r[3]<<=1;
    regs->r[0]=S16(0x8c0843feu,regs->r[2]+2u);regs->r[0]-=regs->r[3];W16(0x8c084402u,regs->r[2]+2u,regs->r[0]);regs->cycles+=7u;
L_084404:
    regs->r[3]=R32(0x8c084404u,regs->r[15]+16u);regs->r[2]=0u;W32(0x8c084408u,regs->r[3]+44u,regs->r[2]);
    regs->r[3]=R32(0x8c08440au,regs->r[15]+16u);regs->r[0]=S16(0x8c08440cu,regs->r[3]+2u);regs->r[0]<<=16;
    W32(0x8c084410u,regs->r[15]+4u,regs->r[0]);regs->r[3]=R32(0x8c084412u,regs->r[15]+16u);
    regs->r[0]=76u;regs->r[3]=R32(0x8c084416u,regs->r[3]+regs->r[0]);regs->r[2]=R32(0x8c084418u,regs->r[15]+4u);
    regs->r[2]+=regs->r[3];W32(0x8c08441cu,regs->r[15]+4u,regs->r[2]);regs->r[0]=S8(0x8c08441eu,regs->r[15]+3u);
    regs->r[0]&=255u;regs->t=(regs->r[0]&1u)==0;regs->cycles+=17u;
    if(regs->t) {regs->cycles+=1u;goto L_084436;}
    regs->r[1]=R32(0x8c084426u,regs->r[15]+16u);regs->r[3]=R32(0x8c084428u,regs->r[1]+28u);
    regs->t=regs->r[3]>>31;regs->r[3]<<=1;regs->r[2]=R32(0x8c08442cu,regs->r[15]+4u);
    regs->r[2]+=regs->r[3];W32(0x8c084430u,regs->r[15]+4u,regs->r[2]);regs->cycles+=8u;goto L_084442;
L_084436:
    regs->r[1]=R32(0x8c084436u,regs->r[15]+16u);regs->r[3]=R32(0x8c084438u,regs->r[1]+28u);
    regs->t=regs->r[3]>>31;regs->r[3]<<=1;regs->r[2]=R32(0x8c08443cu,regs->r[15]+4u);
    regs->r[2]-=regs->r[3];W32(0x8c084440u,regs->r[15]+4u,regs->r[2]);regs->cycles+=6u;
L_084442:
    regs->r[0]=R32(0x8c084442u,regs->r[15]+16u);regs->r[1]=49u;
    regs->r[0]=S8(0x8c084446u,regs->r[1]+regs->r[0]);regs->r[0]&=255u;regs->t=(regs->r[0]&2u)==0;regs->cycles+=6u;
    if(regs->t) {regs->cycles+=1u;goto L_084466;}
    regs->r[2]=R32(0x8c08444eu,regs->r[15]+16u);regs->r[8]=regs->r[2];regs->r[8]+=28u;
    regs->r[5]=R32(0x8c084454u,regs->r[15]+16u);regs->r[5]=R32(0x8c084456u,regs->r[5]+56u);
    regs->r[4]=R32(0x8c084458u,regs->r[15]+16u);regs->r[4]=R32(0x8c08445au,regs->r[4]+28u);
    regs->cycles+=9u;CALL(0x8c08445cu,0x8c0840fau,0x8c084460u);
    W32(0x8c084460u,regs->r[8],regs->r[0]);regs->cycles+=3u;goto L_08447e;
L_084466:
    regs->r[0]=R32(0x8c084466u,regs->r[15]+16u);regs->r[2]=49u;
    regs->r[0]=S8(0x8c08446au,regs->r[2]+regs->r[0]);regs->r[0]&=255u;regs->t=(regs->r[0]&1u)==0;regs->cycles+=6u;
    if(regs->t) {regs->cycles+=1u;goto L_08447e;}
    regs->r[3]=R32(0x8c084472u,regs->r[15]+16u);regs->r[0]=R32(0x8c084474u,regs->r[15]+16u);
    regs->r[0]=R32(0x8c084476u,regs->r[0]+36u);regs->r[1]=R32(0x8c084478u,regs->r[3]+28u);
    regs->r[1]+=regs->r[0];W32(0x8c08447cu,regs->r[3]+28u,regs->r[1]);regs->cycles+=6u;
L_08447e:
    regs->r[3]=R32(0x8c08447eu,regs->r[15]+16u);regs->r[2]=0u;regs->r[0]=84u;
    W32(0x8c084484u,regs->r[3]+regs->r[0],regs->r[2]);regs->r[3]=R32(0x8c084486u,regs->r[15]+16u);
    regs->r[2]=R32(0x8c084488u,regs->r[15]+4u);regs->r[1]=0xffffu;regs->t=(int32_t)regs->r[2]>=0;regs->cycles+=9u;
    if(!regs->t) {regs->cycles+=1u;goto L_084496;}
    regs->r[2]&=regs->r[1];regs->cycles+=3u;goto L_0844a0;
L_084496:
    regs->r[2]=~regs->r[2];regs->r[2]+=1u;regs->r[2]&=regs->r[1];regs->r[2]=~regs->r[2];regs->r[2]+=1u;regs->cycles+=5u;
L_0844a0:
    regs->r[0]=76u;W32(0x8c0844a2u,regs->r[3]+regs->r[0],regs->r[2]);regs->r[3]=R32(0x8c0844a4u,regs->r[15]+16u);
    regs->r[0]=R32(0x8c0844a6u,regs->r[15]+4u);regs->t=(int32_t)regs->r[0]>=0;regs->cycles+=6u;
    if(regs->t) {regs->cycles+=1u;goto L_0844b0;}
    regs->r[2]=0xffffu;regs->r[0]+=regs->r[2];regs->cycles+=2u;
L_0844b0:
    regs->r[0]>>=16;regs->r[0]=(uint32_t)(int32_t)(int16_t)regs->r[0];W16(0x8c0844b4u,regs->r[3]+2u,regs->r[0]);
    regs->r[3]=R32(0x8c0844b6u,regs->r[15]+16u);regs->r[0]=112u;regs->r[2]=S8(0x8c0844bau,regs->r[3]+regs->r[0]);
    regs->t=(regs->r[2]&regs->r[2])==0;regs->cycles+=8u;
    if(regs->t) {regs->cycles+=1u;goto L_0844dc;}
    regs->r[2]=R32(0x8c0844c0u,regs->r[15]+16u);regs->r[8]=regs->r[2];regs->r[8]+=104u;
    regs->r[5]=R32(0x8c0844c6u,regs->r[15]+16u);regs->r[0]=116u;regs->r[5]=R32(0x8c0844cau,regs->r[5]+regs->r[0]);
    regs->r[4]=R32(0x8c0844ccu,regs->r[15]+16u);regs->r[0]=104u;regs->r[4]=R32(0x8c0844d0u,regs->r[4]+regs->r[0]);
    regs->cycles+=11u;CALL(0x8c0844d2u,0x8c0840fau,0x8c0844d6u);
    W32(0x8c0844d6u,regs->r[8],regs->r[0]);regs->cycles+=3u;goto L_0844ee;
L_0844dc:
    regs->r[2]=R32(0x8c0844dcu,regs->r[15]+16u);regs->r[0]=104u;regs->r[3]=R32(0x8c0844e0u,regs->r[15]+16u);
    regs->r[1]=108u;regs->r[1]+=regs->r[3];regs->r[3]=R32(0x8c0844e6u,regs->r[1]);
    regs->r[1]=R32(0x8c0844e8u,regs->r[2]+regs->r[0]);regs->r[1]+=regs->r[3];
    W32(0x8c0844ecu,regs->r[2]+regs->r[0],regs->r[1]);regs->cycles+=9u;
L_0844ee:
    regs->r[15]+=20u;regs->pr=R32(0x8c0844f0u,regs->r[15]);regs->r[15]+=4u;
    regs->r[8]=R32(0x8c0844f2u,regs->r[15]);regs->r[15]+=4u;
    regs->cycles+=5u;regs->pc=regs->pr;return regs->r[0];
}
#undef R32
#undef S8
#undef S16
#undef W8
#undef W16
#undef W32
#undef CALL
