/* SPDX-License-Identifier: MIT */
#include "handoff.h"
static int inside(uint32_t start,uint32_t bytes,uint32_t base,uint32_t total){
 return bytes&&start>=base&&bytes<=total&&start-base<=total-bytes;
}
static int overlap(uint32_t a,uint32_t n,uint32_t b,uint32_t m){
 return a<=b?b-a<n:a-b<m;
}
int tos_check_handoff(const TosBootInfo *b,uint32_t bi,uint32_t ib,uint32_t ie){
 uint32_t image_len;
 if(!b||b->magic!=TOS_BOOT_MAGIC||b->abi!=TOS_BOOT_ABI||b->bytes!=sizeof(*b)||b->flags!=TOS_BOOT_READY||
    b->ram_base!=PXA_RAM_BASE||b->ram_bytes>PXA_RAM_CAP||b->ram_bytes<1024u*1024u||ie<=ib||
    b->width!=240||b->height!=320||b->format!=TOS_RGB565||
    b->fb_stride<480||b->fb_stride>4096||(b->fb_stride&1)||
    (b->fb_phys&1)||(b->mail_phys&3)||(bi&3)||b->fb_bytes<b->fb_stride*320||
    b->mail_bytes!=sizeof(TosMailbox))return 0;
 image_len=ie-ib;
 if(!inside(bi,sizeof(*b),b->ram_base,b->ram_bytes)||
    !inside(ib,image_len,b->ram_base,b->ram_bytes)||
    !inside(b->fb_phys,b->fb_bytes,b->ram_base,b->ram_bytes)||
    !inside(b->mail_phys,b->mail_bytes,b->ram_base,b->ram_bytes))return 0;
 if(overlap(bi,sizeof(*b),ib,image_len)||overlap(bi,sizeof(*b),b->fb_phys,b->fb_bytes)||
    overlap(bi,sizeof(*b),b->mail_phys,b->mail_bytes)||overlap(ib,image_len,b->fb_phys,b->fb_bytes)||
    overlap(ib,image_len,b->mail_phys,b->mail_bytes)||overlap(b->fb_phys,b->fb_bytes,b->mail_phys,b->mail_bytes))return 0;
 return 1;
}
void pxa_clock_init(PxaClock *c,uint32_t ticks){c->ticks=ticks;c->us=0;c->fraction=0;}
uint32_t pxa_clock_update(PxaClock *c,uint32_t ticks){
 /* 3.6864 MHz = 2304/625 ticks per microsecond. Preserve fraction and wrap. */
 uint64_t q=(uint64_t)(uint32_t)(ticks-c->ticks)*625u+c->fraction;
 c->ticks=ticks;c->us+=(uint32_t)(q/2304u);c->fraction=(uint32_t)(q%2304u);
 return c->us;
}
