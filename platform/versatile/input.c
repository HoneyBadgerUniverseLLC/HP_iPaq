/* SPDX-License-Identifier: MIT */
/* Emulator-only PL050 KMI; PS/2 relative mouse as stylus surrogate. */
#include "input.h"
#include <stdint.h>
#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define KB 0x10006000u
#define MS 0x10007000u
#define RXFULL 0x10u
#define TXEMPTY 0x40u
static unsigned release,ext,mp,pressed;
static unsigned char packet[3];
static int send(unsigned base,unsigned c){
 unsigned i;for(i=0;i<20000;++i)if(REG(base+4)&TXEMPTY){REG(base+8)=c;return 1;}return 0;
}
static void enable(unsigned base){
 unsigned i;REG(base)=4;REG(base+0xc)=0;
 for(i=0;i<16&&(REG(base+4)&RXFULL);++i)(void)REG(base+8);
 (void)send(base,0xf4);
 /* Discard only the expected ACKs, with bounded waiting. */
 for(i=0;i<20000;++i)if(REG(base+4)&RXFULL){(void)REG(base+8);break;}
}
void input_init(Appliance *a){
 a->pointer_x=120;a->pointer_y=160;release=ext=mp=pressed=0;enable(KB);enable(MS);
}
static char translate(unsigned c,unsigned e){
 if(e){switch(c){case 0x6b:return 'a';case 0x74:return 'd';case 0x75:return 'w';case 0x72:return 'x';default:return 0;}}
 switch(c){
 case 0x29:return ' ';case 0x31:return 'n';case 0x2d:return 'r';case 0x21:return 'c';
 case 0x3a:return 'm';case 0x4d:return 'p';case 0x1b:return 's';case 0x32:return 'b';
 case 0x1c:return 'a';case 0x23:return 'd';case 0x1d:return 'w';case 0x22:return 'x';
 case 0x24:case 0x5a:return 'e';case 0x33:return 'h';case 0x44:return 'o';
 case 0x2a:return 'v';case 0x4b:return 'l';case 0x3b:return 'j';case 0x42:return 'k';default:return 0;
 }
}
static int clamp(int v,int lim){return v<0?0:v>=lim?lim-1:v;}
int input_poll(Appliance *a){
 unsigned i,c;char k;int dirty=0,x,y;
 for(i=0;i<16&&(REG(KB+4)&RXFULL);++i){
  c=REG(KB+8)&255;
  if(c==0xe0){ext=1;continue;}if(c==0xf0){release=1;continue;}
  k=translate(c,ext);if(k&&!release){appliance_action(a,k);dirty=1;}release=ext=0;
 }
 for(i=0;i<24&&(REG(MS+4)&RXFULL);++i){
  c=REG(MS+8)&255;if(mp==0&&!(c&8))continue;
  packet[mp++]=(unsigned char)c;if(mp!=3)continue;mp=0;
  if(packet[0]&0xc0)continue;
  x=(int)packet[1]-((packet[0]&0x10)?256:0);y=(int)packet[2]-((packet[0]&0x20)?256:0);
  a->pointer_x=clamp(a->pointer_x+x,SCREEN_W);a->pointer_y=clamp(a->pointer_y-y,SCREEN_H);
  a->pointer_visible=1;
  if((packet[0]&1)||pressed)appliance_touch(a,a->pointer_x,a->pointer_y,packet[0]&1);
  pressed=packet[0]&1;dirty=1;
 }
 return dirty;
}
