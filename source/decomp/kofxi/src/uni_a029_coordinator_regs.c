#include "uni.h"
#include <stdlib.h>

#define F8(a) ((uint32_t)(int32_t)(int8_t)memory->read_fast(memory->context,(a),8u))
#define F16(a) ((uint32_t)(int32_t)(int16_t)memory->read_fast(memory->context,(a),16u))
#define F32(a) memory->read_fast(memory->context,(a),32u)
#define W16(pc,a,v) memory->write(memory->context,(pc),(a),(uint16_t)(v),16u)
#define W32(pc,a,v) memory->write(memory->context,(pc),(a),(v),32u)
#define CALL(site,target,ret,charge) do {regs->cycles+=(charge);regs->pr=(ret); \
    regs->pc=(site);calls->invoke_regs(calls->context,(target),regs);} while(0)

/* 0x8C076808 | uni_a029_076808_regs | lifted
 * Entry-only register/frame counterpart of the resource/camera coordinator.
 * Six ordered callees (the first conditional on u32(actor+220)&0x300) stay
 * explicit live-context callbacks. The epilogue keeps the last callee's r0;
 * A029 ignores that return. No runtime registration or acceptance. */
uint32_t uni_a029_076808_regs(UniSec4Regs *regs,const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if(!regs || !calls || !calls->invoke_regs || !memory || !memory->read_fast || !memory->write) abort();
    if(calls->poll) calls->poll(calls->context,0x8c076808u,regs);
    regs->r[15]-=4u;W32(0x8c076808u,regs->r[15],regs->pr);regs->r[15]-=4u;
    W32(0x8c07680cu,regs->r[15],regs->r[4]);
    regs->r[2]=F32(regs->r[15]);regs->r[3]=768u;regs->r[0]=220u;
    regs->r[1]=F32(regs->r[2]+regs->r[0]);
    regs->t=(regs->r[1]&regs->r[3])==0u;regs->cycles+=9u;
    if(regs->t) {regs->cycles+=1u;goto L_076822;}
L_07681a:
    regs->r[4]=F32(regs->r[15]);regs->r[2]=0x8c0a5bf0u;
    CALL(0x8c07681eu,0x8c0a5bf0u,0x8c076822u,4u);
L_076822:
    regs->r[4]=F32(regs->r[15]);regs->r[3]=0x8c087caau;
    CALL(0x8c076826u,0x8c087caau,0x8c07682au,4u);
    regs->r[4]=F32(regs->r[15]);regs->r[3]=0x8c0b1a16u;
    CALL(0x8c07682eu,0x8c0b1a16u,0x8c076832u,4u);
    regs->r[4]=F32(regs->r[15]);regs->r[3]=0x8c0b1a64u;
    CALL(0x8c076836u,0x8c0b1a64u,0x8c07683au,4u);
    regs->r[4]=F32(regs->r[15]);regs->r[3]=0x8c0b1ab4u;
    CALL(0x8c07683eu,0x8c0b1ab4u,0x8c076842u,4u);
    regs->r[4]=F32(regs->r[15]);regs->r[3]=0x8c0b1b94u;
    CALL(0x8c076846u,0x8c0b1b94u,0x8c07684au,4u);
L_07684a:
    regs->r[15]+=4u;regs->pr=F32(regs->r[15]);regs->r[15]+=4u;
    regs->cycles+=4u;regs->pc=regs->pr;return regs->r[0];
}

/* 0x8C078F80 | uni_a029_078f80_regs | lifted
 * Entry-only register/frame counterpart of the selector/timer dispatcher.
 * The 13-entry braf switch calls cell callee 0CF610 from its 13 live cases;
 * that target is composed: the coordinator ABI (uni_a029_coordinator_abi.h)
 * routes it to the verified transcription `uni_8c0cf610` on this register file
 * and stack (same charge/PR/entry poll). The deferred reset 079130 and the
 * defensive tail jump (default case returns without the epilogue) stay
 * original routes through calls->invoke_regs. No runtime registration or
 * acceptance. */
uint32_t uni_a029_078f80_regs(UniSec4Regs *regs,const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if(!regs || !calls || !calls->invoke_regs || !memory || !memory->read_fast || !memory->write) abort();
    if(calls->poll) calls->poll(calls->context,0x8c078f80u,regs);
    regs->r[15]-=4u;W32(0x8c078f80u,regs->r[15],regs->pr);regs->r[15]-=12u;
    W32(0x8c078f84u,regs->r[15]+8u,regs->r[4]);
    regs->r[0]=F32(regs->r[15]+8u);regs->r[1]=1272u;
    regs->r[0]=F16(regs->r[1]+regs->r[0]);regs->r[0]&=0xffffu;regs->r[1]=13u;
    regs->t=regs->r[0]>=regs->r[1];regs->cycles+=10u;
    if(!regs->t) {regs->cycles+=1u;goto L_078f98;}
L_078f94:
    regs->cycles+=2u;goto L_0790cc;
L_078f98:
    regs->t=regs->r[0]>>31;regs->r[0]<<=1;regs->r[1]=regs->r[0];regs->r[0]=0x8c078fa8u;
    regs->r[0]=F16(regs->r[1]+regs->r[0]);
    regs->cycles+=6u;
    {
        const uint32_t target=0x8c078fa4u+regs->r[0];
        switch(target) {
        case 0x8c0790b8u: goto L_0790b8;
        case 0x8c078fc2u: goto L_078fc2;
        case 0x8c078fd6u: goto L_078fd6;
        case 0x8c078feau: goto L_078fea;
        case 0x8c078ffeu: goto L_078ffe;
        case 0x8c079012u: goto L_079012;
        case 0x8c079026u: goto L_079026;
        case 0x8c07903au: goto L_07903a;
        case 0x8c07904eu: goto L_07904e;
        case 0x8c079062u: goto L_079062;
        case 0x8c079076u: goto L_079076;
        case 0x8c079090u: goto L_079090;
        case 0x8c0790a4u: goto L_0790a4;
        default: regs->pc=0x8c078fa0u;
            calls->invoke_regs(calls->context,target,regs);return regs->r[0];
        }
    }
L_078fc2:
    regs->r[6]=24u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c078fceu,0x8c0cf610u,0x8c078fd2u,8u);
    regs->cycles+=2u;goto L_0790d0;
L_078fd6:
    regs->r[6]=25u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c078fe2u,0x8c0cf610u,0x8c078fe6u,8u);
    regs->cycles+=2u;goto L_0790d0;
L_078fea:
    regs->r[6]=26u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c078ff6u,0x8c0cf610u,0x8c078ffau,8u);
    regs->cycles+=2u;goto L_0790d0;
L_078ffe:
    regs->r[6]=27u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c07900au,0x8c0cf610u,0x8c07900eu,8u);
    regs->cycles+=2u;goto L_0790d0;
L_079012:
    regs->r[6]=29u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c07901eu,0x8c0cf610u,0x8c079022u,8u);
    regs->cycles+=2u;goto L_0790d0;
L_079026:
    regs->r[6]=28u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c079032u,0x8c0cf610u,0x8c079036u,8u);
    regs->cycles+=2u;goto L_0790d0;
L_07903a:
    regs->r[6]=34u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c079046u,0x8c0cf610u,0x8c07904au,8u);
    regs->cycles+=2u;goto L_0790d0;
L_07904e:
    regs->r[6]=35u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c07905au,0x8c0cf610u,0x8c07905eu,8u);
    regs->cycles+=2u;goto L_0790d0;
L_079062:
    regs->r[6]=36u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c07906eu,0x8c0cf610u,0x8c079072u,8u);
    regs->cycles+=2u;goto L_0790d0;
L_079076:
    regs->r[6]=37u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c079082u,0x8c0cf610u,0x8c079086u,8u);
    regs->cycles+=2u;goto L_0790d0;
L_079090:
    regs->r[6]=38u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c07909cu,0x8c0cf610u,0x8c0790a0u,8u);
    regs->cycles+=2u;goto L_0790d0;
L_0790a4:
    regs->r[6]=39u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c0790b0u,0x8c0cf610u,0x8c0790b4u,8u);
    regs->cycles+=2u;goto L_0790d0;
L_0790b8:
    regs->r[6]=0u;regs->r[5]=2u;regs->r[4]=F32(regs->r[15]+8u);regs->r[3]=652u;
    regs->r[4]+=regs->r[3];regs->r[2]=0x8c0cf610u;
    CALL(0x8c0790c4u,0x8c0cf610u,0x8c0790c8u,8u);
    regs->cycles+=2u;goto L_0790d0;
L_0790cc:
    regs->cycles+=2u;goto L_0790d0;
L_0790d0:
    regs->r[3]=F32(regs->r[15]+8u);regs->r[0]=1270u;
    regs->r[2]=F16(regs->r[3]+regs->r[0]);
    W32(0x8c0790d6u,regs->r[15],regs->r[2]);
    regs->r[3]=F32(regs->r[15]+8u);regs->r[0]=1270u;
    regs->r[2]=F16(regs->r[3]+regs->r[0]);
    regs->t=(regs->r[2]&regs->r[2])==0u;regs->cycles+=9u;
    if(regs->t) {regs->cycles+=1u;goto L_0790f0;}
L_0790e2:
    regs->r[2]=F32(regs->r[15]+8u);regs->r[0]=1270u;
    regs->r[3]=F16(regs->r[2]+regs->r[0]);regs->r[3]+=0xffffffffu;
    W16(0x8c0790eau,regs->r[2]+regs->r[0],regs->r[3]);
    regs->cycles+=7u;goto L_0790f6;
L_0790f0:
    regs->r[4]=F32(regs->r[15]+8u);
    CALL(0x8c0790f2u,0x8c079130u,0x8c0790f6u,3u);
L_0790f6:
    regs->r[15]+=12u;regs->pr=F32(regs->r[15]);regs->r[15]+=4u;
    regs->cycles+=4u;regs->pc=regs->pr;return regs->r[0];
}
#undef F8
#undef F16
#undef F32
#undef W16
#undef W32
#undef CALL
