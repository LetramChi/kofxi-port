#include "uni.h"
#include <stdlib.h>

#define R32(pc,a) memory->read(memory->context,(pc),(a),32u)
#define S8(pc,a) ((uint32_t)(int32_t)(int8_t)memory->read(memory->context,(pc),(a),8u))
#define S16(pc,a) ((uint32_t)(int32_t)(int16_t)memory->read(memory->context,(pc),(a),16u))
#define F32(a) memory->read_fast(memory->context,(a),32u)
#define F8(a) ((uint32_t)(int32_t)(int8_t)memory->read_fast(memory->context,(a),8u))
#define F16(a) ((uint32_t)(int32_t)(int16_t)memory->read_fast(memory->context,(a),16u))
#define W8(pc,a,v) memory->write(memory->context,(pc),(a),(uint8_t)(v),8u)
#define W16(pc,a,v) memory->write(memory->context,(pc),(a),(uint16_t)(v),16u)
#define W32(pc,a,v) memory->write(memory->context,(pc),(a),(v),32u)
#define CALL(site,target,ret,charge) do {regs->cycles+=(charge);regs->pr=(ret); \
    regs->pc=(site);calls->invoke_regs(calls->context,(target),regs);} while(0)

/* 0x8C0824B8 | uni_a029_0824b8_regs | lifted
 * Entry-only register/frame counterpart of the existing semantic drain.
 * Outgoing arguments live at guest SP; preserve rereads after each push. */
uint32_t uni_a029_0824b8_regs(UniSec4Regs *regs,const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if(!regs || !calls || !calls->invoke_regs || !memory || !memory->read || !memory->write) abort();
    if(calls->poll) calls->poll(calls->context,0x8c0824b8u,regs);
    regs->r[15]-=4u;W32(0x8c0824b8u,regs->r[15],regs->pr);regs->r[15]-=12u;
    W32(0x8c0824bcu,regs->r[15]+8u,regs->r[4]);
    regs->r[2]=0;W32(0x8c0824c0u,regs->r[15]+4u,regs->r[2]);regs->cycles+=7u;
    goto L_0824f8;
L_0824c6:
    regs->r[1]=R32(0x8c0824c6u,regs->r[15]+4u);regs->r[3]=regs->r[1];
    regs->t=regs->r[1]>>31;regs->r[1]<<=1;regs->r[1]+=regs->r[3];regs->r[1]<<=2;
    regs->r[2]=0x8c217928u;regs->r[1]+=regs->r[2];W32(0x8c0824d4u,regs->r[15],regs->r[1]);
    regs->r[0]=S16(0x8c0824d6u,regs->r[1]+10u);
    regs->r[15]-=4u;W32(0x8c0824d8u,regs->r[15],regs->r[0]);
    regs->r[3]=R32(0x8c0824dau,regs->r[15]+4u);regs->r[0]=S16(0x8c0824dcu,regs->r[3]+8u);
    regs->r[15]-=4u;W32(0x8c0824deu,regs->r[15],regs->r[0]);
    regs->r[3]=R32(0x8c0824e0u,regs->r[15]+8u);regs->r[1]=R32(0x8c0824e2u,regs->r[3]);
    regs->r[15]-=4u;W32(0x8c0824e4u,regs->r[15],regs->r[1]);
    regs->r[4]=R32(0x8c0824e6u,regs->r[15]+12u);regs->r[4]=R32(0x8c0824e8u,regs->r[4]+4u);
    regs->r[3]=0x8c0c6338u;CALL(0x8c0824ecu,0x8c0c6338u,0x8c0824f0u,21u);
    regs->r[15]+=12u;regs->r[2]=R32(0x8c0824f2u,regs->r[15]+4u);regs->r[2]+=1u;
    W32(0x8c0824f6u,regs->r[15]+4u,regs->r[2]);regs->cycles+=4u;
L_0824f8:
    regs->r[1]=0x8c217924u;regs->r[3]=S8(0x8c0824fau,regs->r[1]);regs->r[3]&=0xffu;
    regs->r[2]=R32(0x8c0824feu,regs->r[15]+4u);
    regs->t=(int32_t)regs->r[2]>=(int32_t)regs->r[3];regs->cycles+=6u;
    if(!regs->t) {
        regs->cycles+=1u;if(calls->poll) calls->poll(calls->context,0x8c0824c6u,regs);
        goto L_0824c6;
    }
    regs->r[1]=0;regs->r[3]=0x8c217924u;W8(0x8c082508u,regs->r[3],regs->r[1]);
    regs->r[0]=0;regs->r[15]+=12u;regs->pr=R32(0x8c08250eu,regs->r[15]);regs->r[15]+=4u;
    regs->cycles+=8u;regs->pc=regs->pr;return regs->r[0];
}

/* 0x8C0B1804 | uni_a029_0b1804_regs | lifted
 * Entry-only counterpart of the existing pair queue. Preserve signed-word
 * loads, fast-read path and re-reads across aliasable destination writes. */
uint32_t uni_a029_0b1804_regs(UniSec4Regs *regs,const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if(!regs || !calls || !calls->invoke_regs || !memory || !memory->read_fast || !memory->write) abort();
    if(calls->poll) calls->poll(calls->context,0x8c0b1804u,regs);
    regs->r[15]-=4u;W32(0x8c0b1804u,regs->r[15],regs->pr);regs->r[15]-=12u;
    W32(0x8c0b1808u,regs->r[15]+8u,regs->r[4]);
    regs->r[4]=F32(regs->r[15]+8u);regs->r[0]=220u;regs->r[4]=F32(regs->r[4]+regs->r[0]);
    regs->r[3]=0x8c0a3806u;CALL(0x8c0b1812u,0x8c0a3806u,0x8c0b1816u,9u);
    W32(0x8c0b1816u,regs->r[15],regs->r[0]);regs->r[2]=1264u;regs->r[0]=F8(regs->r[2]+regs->r[0]);
    regs->r[0]&=0xffu;regs->t=(regs->r[0]&128u)==0u;regs->cycles+=6u;
    if(!regs->t) {regs->cycles+=1u;goto L_0b1878;}
    regs->r[2]=F32(regs->r[15]+8u);regs->r[3]=788u;regs->r[3]+=regs->r[2];
    W32(0x8c0b1828u,regs->r[15]+4u,regs->r[3]);regs->r[0]=144u;
    regs->r[0]=F16(regs->r[3]+regs->r[0]);regs->r[0]&=0xffffu;
    regs->t=(regs->r[0]&128u)==0u;regs->cycles+=9u;
    if(!regs->t) {regs->cycles+=1u;goto L_0b1878;}
    regs->r[3]=0x8c35a99cu;regs->r[2]=F16(regs->r[3]);regs->r[2]&=0xffffu;
    regs->r[1]=64u;regs->t=(int32_t)regs->r[2]>=(int32_t)regs->r[1];regs->cycles+=6u;
    if(regs->t) {regs->cycles+=1u;goto L_0b1878;}
    regs->r[0]=F16(regs->r[3]);regs->r[0]&=0xffffu;regs->r[0]<<=2;
    regs->t=regs->r[0]>>31;regs->r[0]<<=1;regs->r[2]=F32(regs->r[15]+8u);
    regs->r[3]=0x8c35a79cu;regs->r[3]+=regs->r[0];W32(0x8c0b184eu,regs->r[3],regs->r[2]);
    regs->r[3]=0x8c35a99cu;regs->r[0]=F16(regs->r[3]);regs->r[0]&=0xffffu;regs->r[0]<<=2;
    regs->t=regs->r[0]>>31;regs->r[0]<<=1;regs->r[2]=F32(regs->r[15]+8u);
    regs->r[1]=220u;regs->r[1]+=regs->r[2];regs->r[2]=F32(regs->r[1]);
    regs->r[1]=0x8c35a7a0u;regs->r[1]+=regs->r[0];W32(0x8c0b1866u,regs->r[1],regs->r[2]);
    regs->r[0]=F16(regs->r[3]);regs->r[0]+=1u;W16(0x8c0b186cu,regs->r[3],regs->r[0]);
    regs->r[0]=0;regs->r[15]+=12u;regs->pr=F32(regs->r[15]);regs->r[15]+=4u;
    regs->cycles+=28u;regs->pc=regs->pr;return regs->r[0];
L_0b1878:
    regs->r[0]=0xffffffffu;regs->r[15]+=12u;regs->pr=F32(regs->r[15]);regs->r[15]+=4u;
    regs->cycles+=5u;regs->pc=regs->pr;return regs->r[0];
}
/* 0x8C08258C | uni_a029_08258c_regs | lifted
 * Global stride-8 event queue. The dispatcher remains an explicit original
 * callback: this body is not recovery or closure of 0A2060's object creation. */
uint32_t uni_a029_08258c_regs(UniSec4Regs *regs,const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if(!regs || !calls || !calls->invoke_regs || !memory || !memory->read || !memory->write) abort();
    if(calls->poll) calls->poll(calls->context,0x8c08258cu,regs);
    regs->r[15]-=4u;W32(0x8c08258cu,regs->r[15],regs->pr);regs->r[15]-=12u;
    W32(0x8c082590u,regs->r[15]+8u,regs->r[4]);regs->r[2]=0u;
    W32(0x8c082594u,regs->r[15]+4u,regs->r[2]);regs->cycles+=7u;goto L_0825c0;
L_0825a0:
    regs->r[1]=R32(0x8c0825a0u,regs->r[15]+4u);regs->r[1]<<=2;
    regs->t=regs->r[1]>>31;regs->r[1]<<=1;regs->r[3]=0x8c21795cu;regs->r[1]+=regs->r[3];
    W32(0x8c0825aau,regs->r[15],regs->r[1]);regs->r[5]=R32(0x8c0825acu,regs->r[1]);
    regs->r[5]=R32(0x8c0825aeu,regs->r[5]+16u);regs->r[4]=R32(0x8c0825b0u,regs->r[15]);
    regs->r[4]=R32(0x8c0825b2u,regs->r[4]+4u);regs->r[2]=0x8c0a2060u;
    CALL(0x8c0825b6u,0x8c0a2060u,0x8c0825bau,13u);
    regs->r[3]=R32(0x8c0825bau,regs->r[15]+4u);regs->r[3]+=1u;
    W32(0x8c0825beu,regs->r[15]+4u,regs->r[3]);regs->cycles+=3u;
L_0825c0:
    regs->r[1]=0x8c217958u;regs->r[2]=S8(0x8c0825c2u,regs->r[1]);regs->r[2]&=255u;
    regs->r[3]=R32(0x8c0825c6u,regs->r[15]+4u);regs->t=(int32_t)regs->r[3]>=(int32_t)regs->r[2];
    regs->cycles+=6u;
    if(!regs->t) {
        regs->cycles+=1u;if(calls->poll) calls->poll(calls->context,0x8c0825a0u,regs);
        goto L_0825a0;
    }
    regs->r[1]=0u;regs->r[2]=0x8c217958u;W8(0x8c0825d0u,regs->r[2],regs->r[1]);
    regs->r[0]=0u;regs->r[15]+=12u;regs->pr=R32(0x8c0825d6u,regs->r[15]);regs->r[15]+=4u;
    regs->cycles+=8u;regs->pc=regs->pr;return regs->r[0];
}
#undef R32
#undef S8
#undef S16
#undef F32
#undef F8
#undef F16
#undef W8
#undef W16
#undef W32
#undef CALL
