#include "uni.h"
#include <stdlib.h>

#define S8(pc,a) ((uint32_t)(int32_t)(int8_t)memory->read(memory->context,(pc),(a),8u))
#define S16(pc,a) ((uint32_t)(int32_t)(int16_t)memory->read(memory->context,(pc),(a),16u))
#define R32(pc,a) memory->read(memory->context,(pc),(a),32u)
#define W16(pc,a,v) memory->write(memory->context,(pc),(a),(uint16_t)(v),16u)
#define W32(pc,a,v) memory->write(memory->context,(pc),(a),(v),32u)
#define CALL(site,target,ret,charge) do { regs->cycles+=(charge); regs->pr=(ret); \
    regs->pc=(site); calls->invoke_regs(calls->context,(target),regs); } while(0)

/* 0x8C0991BE | uni_a029_context_regs | lifted
 * Entry-only caller with the original 32-byte guest frame and live registers.
 * This is separate from uni_script_a029's semantic contract. Every callee is
 * explicit; the adapter chooses recovered bodies without changing guest SP.
 * No internal-resume or runtime acceptance is implied. */
uint32_t uni_a029_context_regs(UniSec4Regs *regs,const UniSec4Calls *calls,
                               const UniExtraMemory *memory)
{
    if(!regs || !calls || !calls->invoke_regs || !memory || !memory->read || !memory->write) abort();
    if(calls->poll) calls->poll(calls->context,0x8c0991beu,regs);
    regs->r[15]-=4u; W32(0x8c0991beu,regs->r[15],regs->r[8]);
    regs->r[15]-=4u; W32(0x8c0991c0u,regs->r[15],regs->pr);
    regs->r[15]-=24u;
    W32(0x8c0991c4u,regs->r[15]+20u,regs->r[4]);
    W32(0x8c0991c6u,regs->r[15]+16u,regs->r[5]);
    W32(0x8c0991c8u,regs->r[15]+12u,regs->r[6]);
    regs->r[2]=R32(0x8c0991cau,regs->r[15]+16u);
    regs->r[3]=0x01402800u; regs->r[0]=220u;
    regs->r[1]=R32(0x8c0991d0u,regs->r[2]+regs->r[0]);
    regs->t=(regs->r[1]&regs->r[3])==0u; regs->cycles+=12u;
    if(regs->t) { regs->cycles+=1u; goto L_099220; }
    regs->r[4]=R32(0x8c0991d6u,regs->r[15]+16u); regs->r[2]=0x8c096792u;
    CALL(0x8c0991dau,0x8c096792u,0x8c0991deu,4u);
    W32(0x8c0991deu,regs->r[15]+4u,regs->r[0]);
    regs->r[3]=0x08000000u; regs->r[2]=1172u;
    regs->r[2]=R32(0x8c0991e4u,regs->r[2]+regs->r[0]);
    regs->t=(regs->r[2]&regs->r[3])==0u; regs->cycles+=6u;
    if(regs->t) { regs->cycles+=1u; goto L_099214; }
    regs->r[3]=R32(0x8c0991eau,regs->r[15]+16u);
    regs->r[0]=624u; regs->r[2]=0x18000u;
    regs->r[1]=R32(0x8c0991f0u,regs->r[3]+regs->r[0]); regs->r[1]|=regs->r[2];
    W32(0x8c0991f4u,regs->r[3]+regs->r[0],regs->r[1]); regs->cycles+=8u; goto L_099220;
L_099214:
    regs->r[3]=R32(0x8c099214u,regs->r[15]+16u);
    regs->r[0]=624u; regs->r[2]=0xfffe7fffu;
    regs->r[1]=R32(0x8c09921au,regs->r[3]+regs->r[0]); regs->r[1]&=regs->r[2];
    W32(0x8c09921eu,regs->r[3]+regs->r[0],regs->r[1]); regs->cycles+=6u;
L_099220:
    regs->r[5]=R32(0x8c099220u,regs->r[15]+12u);
    regs->r[4]=R32(0x8c099222u,regs->r[15]+16u); regs->r[3]=0x8c082616u;
    CALL(0x8c099226u,0x8c082616u,0x8c09922au,5u);
    regs->r[0]=R32(0x8c09922au,regs->r[15]+16u);
    regs->r[3]=R32(0x8c09922cu,regs->r[15]+16u); regs->r[2]=1076u; regs->r[2]+=regs->r[3];
    regs->r[3]=S16(0x8c099232u,regs->r[2]); regs->r[0]=S16(0x8c099234u,regs->r[0]);
    regs->r[0]-=regs->r[3]; W16(0x8c099238u,regs->r[15]+10u,regs->r[0]);
    regs->r[0]=R32(0x8c09923au,regs->r[15]+16u);
    regs->r[3]=R32(0x8c09923cu,regs->r[15]+16u); regs->r[2]=1078u; regs->r[2]+=regs->r[3];
    regs->r[3]=S16(0x8c099242u,regs->r[2]); regs->r[0]=S16(0x8c099244u,regs->r[0]+2u);
    regs->r[0]-=regs->r[3]; W16(0x8c099248u,regs->r[15]+8u,regs->r[0]);
    regs->r[3]=R32(0x8c09924au,regs->r[15]+16u); regs->r[0]=1072u; regs->r[3]+=regs->r[0];
    regs->r[0]=S16(0x8c099250u,regs->r[15]+10u); regs->r[2]=S16(0x8c099252u,regs->r[3]);
    regs->r[2]+=regs->r[0]; W16(0x8c099256u,regs->r[3],regs->r[2]);
    regs->r[3]=R32(0x8c099258u,regs->r[15]+16u); regs->r[0]=1074u; regs->r[3]+=regs->r[0];
    regs->r[0]=S16(0x8c09925eu,regs->r[15]+8u); regs->r[2]=S16(0x8c099260u,regs->r[3]);
    regs->r[2]+=regs->r[0]; W16(0x8c099264u,regs->r[3],regs->r[2]);
    regs->r[6]=R32(0x8c099266u,regs->r[15]+16u); regs->r[0]=140u;
    regs->r[6]=S8(0x8c09926au,regs->r[6]+regs->r[0]);
    regs->r[5]=R32(0x8c09926cu,regs->r[15]+16u); regs->r[3]=616u; regs->r[5]+=regs->r[3];
    regs->r[4]=R32(0x8c099272u,regs->r[15]+16u); regs->r[2]=0x8c0844fcu;
    CALL(0x8c099276u,0x8c0844fcu,0x8c09927au,40u);
    regs->r[4]=R32(0x8c09927au,regs->r[15]+16u); regs->r[3]=1528u; regs->r[4]+=regs->r[3];
    regs->r[2]=0x8c084a34u; CALL(0x8c099282u,0x8c084a34u,0x8c099286u,6u);
    regs->r[3]=R32(0x8c099286u,regs->r[15]+16u); regs->r[2]=0x01e03c00u; regs->r[0]=220u;
    regs->r[1]=R32(0x8c09928cu,regs->r[3]+regs->r[0]);
    regs->t=(regs->r[1]&regs->r[2])==0u; regs->cycles+=6u;
    if(regs->t) { regs->cycles+=1u; goto L_0992d4; }
    regs->r[3]=R32(0x8c099292u,regs->r[15]+16u); regs->r[8]=1082u; regs->r[8]+=regs->r[3];
    regs->r[4]=R32(0x8c099298u,regs->r[15]+16u); regs->r[3]=0x8c0965a4u;
    CALL(0x8c09929cu,0x8c0965a4u,0x8c0992a0u,7u);
    W16(0x8c0992a0u,regs->r[8],regs->r[0]); regs->cycles+=3u; goto L_0992dc;
L_0992d4:
    regs->r[1]=R32(0x8c0992d4u,regs->r[15]+16u); regs->r[3]=0u; regs->r[0]=1082u;
    W16(0x8c0992dau,regs->r[1]+regs->r[0],regs->r[3]); regs->cycles+=4u;
L_0992dc:
    regs->r[3]=R32(0x8c0992dcu,regs->r[15]+16u); regs->r[0]=1070u; regs->r[2]=4095u;
    regs->r[1]=S16(0x8c0992e2u,regs->r[3]+regs->r[0]); regs->r[1]&=regs->r[2];
    W16(0x8c0992e6u,regs->r[3]+regs->r[0],regs->r[1]);
    regs->r[0]=R32(0x8c0992e8u,regs->r[15]+16u);
    regs->r[3]=R32(0x8c0992eau,regs->r[15]+16u); regs->r[1]=1070u; regs->r[1]+=regs->r[3];
    regs->r[3]=S16(0x8c0992f0u,regs->r[1]); regs->r[3]=~regs->r[3]; regs->r[1]=1082u;
    regs->r[0]=S16(0x8c0992f6u,regs->r[1]+regs->r[0]); regs->r[0]&=regs->r[3];
    W16(0x8c0992fau,regs->r[15]+2u,regs->r[0]); regs->r[0]&=0xffffu;
    regs->t=(regs->r[0]&regs->r[0])==0u; regs->cycles+=19u;
    if(regs->t) { regs->cycles+=1u; goto L_099328; }
    regs->r[3]=R32(0x8c099302u,regs->r[15]+16u); regs->r[0]=242u;
    regs->r[2]=S16(0x8c099306u,regs->r[3]+regs->r[0]); regs->r[2]&=0xffffu; regs->r[3]=0xffffu;
    regs->t=regs->r[2]==regs->r[3]; regs->cycles+=7u;
    if(regs->t) { regs->cycles+=1u; goto L_09931c; }
    regs->r[0]=0u; regs->r[15]+=24u;
    regs->pr=R32(0x8c099314u,regs->r[15]); regs->r[15]+=4u;
    regs->r[8]=R32(0x8c099316u,regs->r[15]); regs->r[15]+=4u;
    regs->cycles+=6u; regs->pc=regs->pr; return regs->r[0];
L_09931c:
    regs->r[0]=32u; regs->r[15]+=24u;
    regs->pr=R32(0x8c099320u,regs->r[15]); regs->r[15]+=4u;
    regs->r[8]=R32(0x8c099322u,regs->r[15]); regs->r[15]+=4u;
    regs->cycles+=6u; regs->pc=regs->pr; return regs->r[0];
L_099328:
    regs->r[4]=R32(0x8c099328u,regs->r[15]+16u); regs->r[3]=0x8c0965a4u;
    CALL(0x8c09932cu,0x8c0965a4u,0x8c099330u,4u);
    regs->r[4]=R32(0x8c099330u,regs->r[15]+16u); regs->r[3]=0x8c0824b8u;
    CALL(0x8c099334u,0x8c0824b8u,0x8c099338u,4u);
    regs->r[4]=R32(0x8c099338u,regs->r[15]+16u); regs->r[3]=0x8c08258cu;
    CALL(0x8c09933cu,0x8c08258cu,0x8c099340u,4u);
    regs->r[4]=R32(0x8c099340u,regs->r[15]+16u); regs->r[3]=0x8c08d898u;
    CALL(0x8c099344u,0x8c08d898u,0x8c099348u,4u);
    regs->r[4]=R32(0x8c099348u,regs->r[15]+16u); regs->r[3]=0x8c076808u;
    CALL(0x8c09934cu,0x8c076808u,0x8c099350u,4u);
    regs->r[4]=R32(0x8c099350u,regs->r[15]+16u); regs->r[3]=0x8c0b1804u;
    CALL(0x8c099354u,0x8c0b1804u,0x8c099358u,4u);
    regs->r[4]=R32(0x8c099358u,regs->r[15]+16u); regs->r[3]=0x8c078f80u;
    CALL(0x8c09935cu,0x8c078f80u,0x8c099360u,4u);
    regs->r[4]=R32(0x8c099360u,regs->r[15]+16u); regs->r[3]=0x8c079230u;
    CALL(0x8c099364u,0x8c079230u,0x8c099368u,4u);
    regs->r[0]=0u; regs->r[15]+=24u;
    regs->pr=R32(0x8c09936cu,regs->r[15]); regs->r[15]+=4u;
    regs->r[8]=R32(0x8c09936eu,regs->r[15]); regs->r[15]+=4u;
    regs->cycles+=6u; regs->pc=regs->pr; return regs->r[0];
}
#undef S8
#undef S16
#undef R32
#undef W16
#undef W32
#undef CALL
