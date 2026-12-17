/* SPDX-License-Identifier: MIT */
#ifndef TESSERA_PXA_HANDOFF_H
#define TESSERA_PXA_HANDOFF_H
#include <stdint.h>
/* Loader contract, not a current HaRET ABI. All addresses physical and uncached. */
#define PXA_RAM_BASE UINT32_C(0xa0000000)
#define PXA_RAM_CAP UINT32_C(0x04000000)
#define TOS_BOOT_MAGIC UINT32_C(0x42534f54) /* TOSB */
#define TOS_BOOT_ABI 1u
#define TOS_BOOT_READY 15u /* verified SDRAM, RGB565 scanout, other DMA quiesced, cache/MMU off */
#define TOS_RGB565 1u
#define TOS_MAIL_MAGIC UINT32_C(0x4d534f54)
#define TOS_MAIL_ABI 1u
#define TOS_EVENT_KEY 1u
#define TOS_EVENT_TOUCH 2u
typedef struct {
 uint32_t magic,abi,bytes,flags,ram_base,ram_bytes,fb_phys,fb_stride,fb_bytes,
          width,height,format,mail_phys,mail_bytes;
} TosBootInfo;
typedef struct {
 uint32_t magic,abi,status,cpu_id,timer_ticks,gen,pop,mode;
 uint32_t seq,event,key,x,y,pressed,ack;
} TosMailbox;
typedef struct {uint32_t ticks,us,fraction;} PxaClock;
/* Validate addresses using subtraction and non-overlap before touching them. */
int tos_check_handoff(const TosBootInfo *b,uint32_t info_phys,uint32_t image_begin,uint32_t image_end);
void pxa_clock_init(PxaClock *c,uint32_t ticks);
uint32_t pxa_clock_update(PxaClock *c,uint32_t ticks);
#endif
