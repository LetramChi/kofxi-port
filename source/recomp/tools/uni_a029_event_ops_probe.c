#include "uni_a029_event_ops.h"

/* Test-only access to the C99 primitives; no guest address or runtime override. */
void kofxi_event_ops_probe(UniExtraFpuRegs *fpu,unsigned op,unsigned n,unsigned m,
                           uint32_t a,uint32_t b,const UniExtraMemory *memory)
{
    switch(op) {
    case 0: fpu->integer.r[0]=event_shad(a,b);break;
    case 1: fpu->integer.r[0]=event_addc(&fpu->integer,a,b);break;
    case 2: event_set_dr(fpu,n,(double)(int32_t)a);break;
    case 3: event_set_fr(fpu,n,(float)(int32_t)a);break;
    case 4: event_set_fr(fpu,n,fmaf(event_fr(fpu,0),event_fr(fpu,m),event_fr(fpu,n)));break;
    case 5: fpu->fpul=event_ftrc(event_fr(fpu,n));break;
    case 6: fpu->fpul=event_ftrc(event_get_dr(fpu,n));break;
    case 7: event_pair_load(fpu,n,event_pair_store(fpu,m));break;
    case 8: event_write_pair(memory,a,event_pair_store(fpu,n));break;
    case 9: event_pair_load(fpu,n,event_read_pair(memory,a));break;
    case 10: fpu->integer.r[0]=event_f2u(event_u2f(a));break;
    }
}
