/* SPDX-License-Identifier: MIT */
/* QEMU VersatilePB reference board. Never run this MMIO map on the iPAQ. */
#include <stdint.h>
#include "appliance.h"
#define MMIO(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define UART 0x101f1000u
#define LCD 0x10120000u
#define TIMER 0x101e2000u
static uint16_t framebuffer[SCREEN_W*SCREEN_H] __attribute__((aligned(16)));
static Appliance app;
static void putc_uart(char c){while(MMIO(UART+0x18)&0x20){}MMIO(UART)=(unsigned char)c;}
static void puts_uart(const char *s){while(*s)putc_uart(*s++);}
static void number(unsigned long n){char t[12];unsigned i=0;do{t[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)putc_uart(t[--i]);}
static void status(void){
 puts_uart("STATUS mode=");number(app.grid.mode);puts_uart(" gen=");number(app.grid.generation);
 puts_uart(" pop=");number(app.grid.population);puts_uart(" run=");number(app.running);puts_uart("\r\n");
}
static void hw_init(void){
 MMIO(UART+0x30)=0;MMIO(UART+0x24)=13;MMIO(UART+0x28)=1;
 MMIO(UART+0x2c)=0x70;MMIO(UART+0x30)=0x301;
 MMIO(TIMER+0x08)=0;MMIO(TIMER)=0xffffffffu;MMIO(TIMER+0x08)=0x82;
 MMIO(LCD+0x18)=0;
 MMIO(LCD)=((SCREEN_W/16-1)<<2);MMIO(LCD+4)=SCREEN_H-1;
 MMIO(LCD+8)=1u<<26;
 MMIO(LCD+0x10)=(uint32_t)(uintptr_t)framebuffer;
 MMIO(LCD+0x18)=0x801u|(1u<<5)|(4u<<1)|(1u<<8);
}
void boot_main(void){
 int c;
 hw_init();appliance_init(&app);appliance_draw(&app,framebuffer);
 puts_uart("TESSERA/OS 0.1 ALPHA - ARMv5TE bare metal\r\n");
 puts_uart("SPACE run, N step, R random, C clear, M rule, P seed, S rate, B wrap\r\n");
 puts_uart("W A X D move, E edit, ? status\r\n");status();
 for(;;){
  if(!(MMIO(UART+0x18)&0x10)){
   c=(int)(MMIO(UART)&255);if(c>='A'&&c<='Z')c+=32;
   if(c!='\r'&&c!='\n'){
    if(c!='?') {appliance_action(&app,(char)c);appliance_draw(&app,framebuffer);}
    status();
   }
  }
  if(appliance_tick(&app,0xffffffffu-MMIO(TIMER+4)))appliance_draw(&app,framebuffer);
 }
}
