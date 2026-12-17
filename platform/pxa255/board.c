/* SPDX-License-Identifier: MIT */
/* Unqualified PXA255 RAM-handoff backend. It assumes an established LCD DMA
   framebuffer, never configures panel pins/timing, and never writes flash. */
#include "appliance.h"
#include "handoff.h"
extern unsigned char __image_begin[],__stack_top[];
#define REG32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))
#define OSCR UINT32_C(0x40a00010)
static Appliance app;
static uint16_t pixels[SCREEN_W*SCREEN_H];
static uint32_t hardware_id(void){uint32_t r;__asm__ volatile("mrc p15,0,%0,c0,c0,0":"=r"(r));return r;}
static void present(const TosBootInfo *b){
 unsigned x,y;
 for(y=0;y<SCREEN_H;++y){
  volatile uint16_t *row=(volatile uint16_t *)(uintptr_t)(b->fb_phys+y*b->fb_stride);
  for(x=0;x<SCREEN_W;++x)row[x]=pixels[y*SCREEN_W+x];
 }
}
static void render(const TosBootInfo *b){appliance_draw(&app,pixels);present(b);}
void pxa_boot_main(const TosBootInfo *b){
 volatile TosMailbox *m;PxaClock time;uint32_t now,cpu,last=0,seq;
 if(!tos_check_handoff(b,(uint32_t)(uintptr_t)b,(uint32_t)(uintptr_t)__image_begin,(uint32_t)(uintptr_t)__stack_top))return;
 m=(volatile TosMailbox *)(uintptr_t)b->mail_phys;
 m->magic=TOS_MAIL_MAGIC;m->abi=TOS_MAIL_ABI;m->status=1;m->ack=m->seq;
 cpu=hardware_id();m->cpu_id=cpu;
 /* PXA255 A0 and Unicorn PXA255 model; reject other CPUs before MMIO. */
 if(cpu!=0x69052d06u&&cpu!=0x69052d00u){m->status=0x80000001u;return;}
 appliance_init(&app);tg_catalog_load(&app.grid,10);app.seed_index=10;
 pxa_clock_init(&time,REG32(OSCR));app.running=1;render(b);m->status=2;
 for(;;){
  int dirty=0;
  now=pxa_clock_update(&time,REG32(OSCR));
  seq=m->seq;
  if(seq!=m->ack){
   uint32_t ev=m->event,x=m->x,y=m->y,key=m->key,down=m->pressed;
   /* Single producer, only write new event when prior sequence acknowledged. */
   if(ev==TOS_EVENT_KEY&&key<128){appliance_action(&app,(char)key);dirty=1;}
   if(ev==TOS_EVENT_TOUCH&&x<SCREEN_W&&y<SCREEN_H&&down<=1)dirty|=appliance_touch(&app,(int)x,(int)y,down);
   m->ack=seq;
  }
  if(appliance_tick(&app,now))dirty=1;
  if(dirty)render(b);
  if((uint32_t)(now-last)>=100000||dirty){
   m->timer_ticks=time.ticks;m->gen=(uint32_t)app.grid.generation;m->pop=(uint32_t)app.grid.population;m->mode=app.grid.mode;last=now;
  }
 }
}
