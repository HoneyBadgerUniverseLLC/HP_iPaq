/* SPDX-License-Identifier: MIT */
#include "handoff.h"
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
int main(void){
 const uint32_t I=0xa0010000u,B=0xa0100000u,E=0xa0140000u;
 TosBootInfo x={TOS_BOOT_MAGIC,TOS_BOOT_ABI,sizeof(TosBootInfo),TOS_BOOT_READY,
 PXA_RAM_BASE,PXA_RAM_CAP,0xa0200000u,512,512*320,240,320,TOS_RGB565,0xa0300000u,sizeof(TosMailbox)};
 TosBootInfo orig=x;PxaClock c;unsigned i;
 assert(sizeof(TosBootInfo)==56&&sizeof(TosMailbox)==60);
 assert(tos_check_handoff(&x,I,B,E));
 #define REJECT(field,value) do{x=orig;x.field=(value);assert(!tos_check_handoff(&x,I,B,E));}while(0)
 REJECT(magic,0);REJECT(abi,2);REJECT(bytes,4);REJECT(flags,0);REJECT(ram_base,0);
 REJECT(ram_bytes,UINT32_MAX);REJECT(fb_stride,481);REJECT(fb_stride,UINT32_MAX);
 REJECT(fb_phys,B);REJECT(fb_phys,0);REJECT(fb_phys,0xa3fffff0u);REJECT(fb_bytes,UINT32_MAX);
 REJECT(mail_phys,orig.fb_phys);REJECT(mail_phys,I);REJECT(mail_phys,B);REJECT(mail_phys,0xffffffffu);
 REJECT(width,320);REJECT(format,3);REJECT(mail_bytes,0);x=orig;
 assert(!tos_check_handoff(&x,B,B,E));assert(!tos_check_handoff(&x,I,E,B));assert(!tos_check_handoff(&x,I+1,B,E));
 pxa_clock_init(&c,0xfffffff0u);assert(pxa_clock_update(&c,0xfffffff0u+3686400u)==1000000u);
 pxa_clock_init(&c,0);for(i=1;i<=2304;++i)pxa_clock_update(&c,i);assert(c.us==625&&c.fraction==0);
 pxa_clock_init(&c,123);assert(pxa_clock_update(&c,123+3686400u*1000u)==1000000000u);
 puts("PASS PXA255 boot-contract range/overlap guards and timer conversion/rollover");
 return 0;
}
