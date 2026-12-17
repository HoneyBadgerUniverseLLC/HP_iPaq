/* SPDX-License-Identifier: MIT */
#include "storage.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef struct {unsigned type,mbr,loop,longfile,fail,invalid;} Disk;
static void w16(uint8_t *p,unsigned v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void w32(uint8_t *p,uint32_t v){w16(p,v);w16(p+2,v>>16);}
static int read_fake(void *d0,uint32_t sector,uint8_t s[512]){
 Disk *d=d0;unsigned base=d->mbr?8:0,fs=d->type==16?32:550,
 total=d->type==16?32768:70000,fat_start=1,root_start=1+2*fs,
 data_start=root_start+(d->type==16?32:0),first=d->type==16?2:3,spc=d->type==16?4:1;
 memset(s,0,512);
 if(d->mbr&&sector==0){s[446+4]=d->type==16?6:0x0c;w32(s+454,base);w32(s+458,total);s[510]=0x55;s[511]=0xaa;return 1;}
 assert(sector>=base);sector-=base;
 if(sector==0){
  w16(s+11,d->invalid?1024:512);s[13]=(uint8_t)spc;w16(s+14,1);s[16]=2;
  w16(s+17,d->type==16?512:0);if(d->type==16){w16(s+19,total);w16(s+22,fs);}
  else{w32(s+32,total);w32(s+36,fs);w32(s+44,2);}
  s[510]=0x55;s[511]=0xaa;return 1;
 }
 if(sector==fat_start){
  if(d->type==16)w16(s+first*2,d->loop?first:0xffffu);
  else{w32(s+8,0x0fffffffu);w32(s+first*4,d->loop?first:4);w32(s+16,0x0fffffffu);}
  return 1;
 }
 if(sector==root_start){
  memcpy(s,"TESSERA RLE",11);s[11]=0x20;w16(s+26,first);
  w32(s+28,d->longfile?8193:600);return 1;
 }
 if(sector==data_start+(first-2)*spc){if(d->fail)return 0;memset(s,'A',512);return 1;}
 if(sector==data_start+(first-2)*spc+1){memset(s,'B',512);return 1;}
 return 1;
}
int main(void){
 Disk d={0};TosBlockDevice dev={&d,read_fake,70008};TosFat fat;
 uint8_t out[8192];size_t n;unsigned type,mbr;
 for(type=16;type<=32;type+=16)for(mbr=0;mbr<2;++mbr){
  d.type=type;d.mbr=mbr;
  assert(tos_fat_mount(&fat,&dev)==1&&fat.kind==type);
  assert(tos_fat_read(&fat,"TESSERA RLE",out,sizeof out,&n)==1&&n==600&&out[0]=='A'&&out[511]=='A'&&out[512]=='B'&&out[599]=='B');
  assert(tos_fat_read(&fat,"MISSING RLE",out,sizeof out,&n)==0);
  d.longfile=1;assert(tos_fat_read(&fat,"TESSERA RLE",out,sizeof out,&n)==TOS_FAT_LARGE);d.longfile=0;
  d.loop=1;assert(tos_fat_read(&fat,"TESSERA RLE",out,sizeof out,&n)==TOS_FAT_BAD);d.loop=0;
  d.fail=1;assert(tos_fat_read(&fat,"TESSERA RLE",out,sizeof out,&n)==TOS_FAT_IO);d.fail=0;
  d.invalid=1;assert(tos_fat_mount(&fat,&dev)!=1);d.invalid=0;
 }
 puts("PASS read-only FAT16/FAT32 root files, MBR, multi-sector/fragmented data, malformed BPB, cyclic chain and IO guards");
 return 0;
}
