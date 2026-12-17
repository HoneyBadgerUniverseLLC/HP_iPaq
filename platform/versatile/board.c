/* SPDX-License-Identifier: MIT */
/* QEMU VersatilePB reference board. Never run this MMIO map on the iPAQ. */
#include <stdint.h>
#include "appliance.h"
#include "input.h"
#include "sd.h"
#define MMIO(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define UART 0x101f1000u
#define LCD 0x10120000u
#define TIMER 0x101e2000u
static uint16_t framebuffer[SCREEN_W*SCREEN_H] __attribute__((aligned(16)));
static Appliance app;
static char rle[TG_RLE_CAP];
static unsigned rle_len, importing, overflow;
static TosFat fat;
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
static int serial_command(int c){
 if(importing){
  if(c==27){importing=0;puts_uart("RLE CANCELLED\r\n");return 0;}
  if(c==4){
   importing=0;
   if(overflow||!appliance_import_rle(&app,rle,rle_len)){puts_uart("RLE REJECTED\r\n");return 0;}
   puts_uart("RLE IMPORT OK\r\n");return 1;
  }
  if(rle_len<TG_RLE_CAP)rle[rle_len++]=(char)c;else overflow=1;
  return 0;
 }
 if(c>='A'&&c<='Z')c+=32;
 if(c=='i'){importing=1;overflow=rle_len=0;app.running=0;puts_uart("RLE READY; CTRL-D FINISH, ESC CANCEL\r\n");return 1;}
 if(c=='u'){
  size_t n=tg_rle_export(&app.grid,rle,sizeof rle);
  if(n){puts_uart("RLE BEGIN\r\n");puts_uart(rle);puts_uart("RLE END\r\n");}
  else puts_uart("RLE EXPORT UNAVAILABLE FOR THIS RULE\r\n");return 0;
 }
 if(c=='\r'||c=='\n'||c=='?')return 0;
 appliance_action(&app,(char)c);return 1;
}
static void load_card(void){
 TosBlockDevice d;unsigned req=app.card_request;size_t n;int rc,ok=0;
 app.card_request=0;
 if(!ref_sd_open(&d)){puts_uart("CARD UNAVAILABLE\r\n");goto end;}
 puts_uart("CARD SECTORS ");number(d.sectors);puts_uart("\r\n");
 rc=tos_fat_mount(&fat,&d);
 if(rc!=TOS_FAT_OK){puts_uart("CARD FILESYSTEM REJECTED\r\n");goto end;}
 rc=tos_fat_read(&fat,req==1?"TESSERA RLE":"TESSERA SAV",(uint8_t *)rle,sizeof rle,&n);
 if(rc!=TOS_FAT_OK){puts_uart("CARD FILE NOT AVAILABLE\r\n");goto end;}
 ok=req==1?appliance_import_rle(&app,rle,n):appliance_import_snapshot(&app,(uint8_t *)rle,n);
 puts_uart(ok?"CARD IMPORT OK\r\n":"CARD CONTENT REJECTED\r\n");
end:
 app.card_result=ok?1:2;appliance_draw(&app,framebuffer);status();
}
void boot_main(void){
 int c;
 hw_init();appliance_init(&app);app.card_supported=1;input_init(&app);appliance_draw(&app,framebuffer);
 puts_uart("TESSERA/OS 0.2 ALPHA - ARMv5TE bare metal\r\n");
 puts_uart("SPACE run, N step, R random, C clear, M rule, P seed, S rate, B wrap\r\n");
 puts_uart("W A X D move, E edit, ? status\r\n");
 puts_uart("H controls, O undo, V save RAM, L load RAM, I import RLE, U export RLE, J/K read SD RLE/snapshot\r\n");status();
 for(;;){
  if(!(MMIO(UART+0x18)&0x10)){
   c=(int)(MMIO(UART)&255);
   {unsigned was_importing=importing;int changed=serial_command(c);
    if(changed)appliance_draw(&app,framebuffer);
    if(!importing&&(!was_importing||c==4||c==27)&&c!='\r'&&c!='\n')status();}

  }
  if(input_poll(&app))appliance_draw(&app,framebuffer);
  if(app.card_request&&!importing)load_card();
  if(appliance_tick(&app,0xffffffffu-MMIO(TIMER+4)))appliance_draw(&app,framebuffer);
 }
}
