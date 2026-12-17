/* SPDX-License-Identifier: MIT */
/* Reference board only. Polling PL181, SD memory, read commands only. */
#include "sd.h"
#define MCI UINT32_C(0x10005000)
#define R(o) (*(volatile uint32_t *)(uintptr_t)(MCI+(o)))
#define STAT 0x34
#define CLEAR 0x38
#define RX_AVAIL (1u<<21)
#define DATA_ERR 0x3au
#define CMD_TIMEOUT (1u<<2)
#define CMD_CRC (1u<<0)
#define CMD_DONE (1u<<6)
#define CMD_SENT (1u<<7)
#define DATA_END (1u<<8)
#define LIMIT 200000u
typedef struct {uint32_t rca,sectors;unsigned high;} Card;
static Card card;
static int command(unsigned n,uint32_t arg,unsigned type,uint32_t *response){
 unsigned i;uint32_t s;
 R(CLEAR)=0x7ffu;R(8)=arg;
 R(0xc)=n|0x400u|(type?0x40u:0)|(type==2?0x80u:0);
 for(i=0;i<LIMIT;++i){
  s=R(STAT);
  if(s&CMD_TIMEOUT)return 0;
  if(type==0){if(s&CMD_SENT)return 1;}
  else if((s&CMD_DONE)||(type==3&&(s&CMD_CRC))){
   if(type!=3&&(s&CMD_CRC))return 0;
   if(response){response[0]=R(0x14);if(type==2){response[1]=R(0x18);response[2]=R(0x1c);response[3]=R(0x20);}}
   return 1;
  }else if(s&CMD_CRC)return 0;
 }
 return 0;
}
static int sector_read(void *opaque,uint32_t sector,uint8_t data[512]){
 Card *c=opaque;uint32_t s,v,r[1],arg;unsigned k,i;
 if(sector>=c->sectors||(!c->high&&sector>0x7fffffu))return 0;
 arg=c->high?sector:sector*512u;
 R(0x2c)=0;R(CLEAR)=0x7ffu;R(0x24)=0xffffffffu;R(0x28)=512;
 /* Arm receive state machine, then issue a single-block read. */
 R(0x2c)=0x93;
 if(!command(17,arg,1,r)||(r[0]&0xfdffe008u)){R(0x2c)=0;return 0;}
 for(k=0;k<128;++k){
  for(i=0;i<LIMIT;++i){s=R(STAT);if(s&DATA_ERR){R(0x2c)=0;return 0;}if(s&RX_AVAIL)break;}
  if(i==LIMIT){R(0x2c)=0;return 0;}
  v=R(0x80);data[k*4]=(uint8_t)v;data[k*4+1]=(uint8_t)(v>>8);data[k*4+2]=(uint8_t)(v>>16);data[k*4+3]=(uint8_t)(v>>24);
 }
 for(i=0;i<LIMIT;++i){s=R(STAT);if(s&DATA_ERR){R(0x2c)=0;return 0;}if(s&DATA_END)break;}
 R(0x2c)=0;R(CLEAR)=0x7ffu;return i<LIMIT;
}
int ref_sd_open(TosBlockDevice *d){
 uint32_t r[4],csd[4];unsigned i,v2=0;
 card.sectors=0;card.high=0;card.rca=0;
 R(0x2c)=0;R(0x3c)=0;R(0x40)=0;R(0)=3;R(4)=0x1c6;
 if(!command(0,0,0,0))return 0;
 if(command(8,0x1aau,1,r)&&((r[0]&0xfffu)==0x1aau))v2=1;
 for(i=0;i<1000;++i){
  if(!command(55,0,1,r)||!command(41,0x00ff8000u|(v2?0x40000000u:0),3,r))return 0;
  if(r[0]&0x80000000u)break;
 }
 if(i==1000)return 0;
 card.high=(r[0]>>30)&1;
 if(!command(2,0,2,r)||!command(3,0,1,r))return 0;
 card.rca=r[0]&0xffff0000u;if(!card.rca||!command(9,card.rca,2,csd))return 0;
 if((csd[0]>>30)==1){
  uint32_t size=((csd[1]&0x3fu)<<16)|(csd[2]>>16);
  if(size>=0x3fffffu)return 0;
  card.sectors=(size+1u)*1024u;
 }else if((csd[0]>>30)==0){
  uint32_t len=(csd[1]>>16)&15u,size=((csd[1]&0x3ffu)<<2)|(csd[2]>>30),mult=(csd[2]>>15)&7u;
  if(len<9||len>11)return 0;
  card.sectors=(size+1u)<<(mult+2u+len-9u);
 }else return 0;
 if(!card.sectors||!command(7,card.rca,1,r)||(!card.high&&!command(16,512,1,r)))return 0;
 R(4)=0x100;
 d->context=&card;d->read=sector_read;d->sectors=card.sectors;return 1;
}
