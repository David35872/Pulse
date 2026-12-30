#define ENTRY(fn)
#include <assert.h>
#include "../src/main.c"
int main(void){
 Pack p={0};p.magic=0x31475050;p.mode=COMP_GAME;p.sum=packHash(&p);
 assert(validPack(&p));
 p.mode=AAA_GAME;assert(!validPack(&p));
 p.mode=CUSTOM_GAME;p.values[CPU]=1;p.sum=packHash(&p);assert(!validPack(&p));
 p.values[CPU]=3;p.sum=packHash(&p);assert(validPack(&p));
 p.values[GPU]=7;p.sum=packHash(&p);assert(!validPack(&p));
 p.values[GPU]=1;p.values[AFF]=1;groups=1;nsets=ncpu=8;layout=44;p.topology=topologyId();
 p.aff.bits[0]=0xff;p.sum=packHash(&p);assert(validPack(&p));
 physicalCore[3]=3;assert(!validPack(&p));physicalCore[3]=0;
 p.aff.bits[0]=0x100;p.sum=packHash(&p);assert(!validPack(&p));
 p.aff.bits[0]=0x1;p.values[SETS]=1;flip(&p.sets,8);p.sum=packHash(&p);assert(!validPack(&p));
 flip(&p.sets,8);flip(&p.sets,7);p.sum=packHash(&p);assert(validPack(&p));
 return 0;
}
