/* SPDX-License-Identifier: MIT */
/* Bounded, sector-at-a-time, read-only FAT16/FAT32 root file reader. */
#include "storage.h"
#include <string.h>
static unsigned le16(const uint8_t *p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static uint32_t le32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static int sig(const uint8_t *s){return s[510]==0x55&&s[511]==0xaa;}
static int read_sector(TosFat *f,uint32_t lba){
 return lba<f->dev.sectors&&f->dev.read(f->dev.context,lba,f->sector);
}
static int bounded(uint32_t base,uint32_t count,uint32_t cap){return count&&base<cap&&count<=cap-base;}
static int parse_bpb(TosFat *f,uint32_t base,uint32_t limit){
 const uint8_t *s=f->sector;
 uint32_t total,fs,res,root,overhead,clusters,rootcl=0,fats;
 unsigned spc,ents,kind;
 if(!sig(s)||le16(s+11)!=512)return 0;
 spc=s[13];res=le16(s+14);fats=s[16];ents=le16(s+17);
 if(!spc||spc>128||(spc&(spc-1))||!res||fats<1||fats>2)return 0;
 total=le16(s+19);if(!total)total=le32(s+32);
 fs=le16(s+22);if(!fs)fs=le32(s+36);
 if(!total||total>limit||!bounded(base,total,f->dev.sectors)||!fs)return 0;
 root=(ents*32u+511u)/512u;
 if((uint64_t)res+(uint64_t)fs*fats+root>=total)return 0;
 overhead=res+fs*fats+root;clusters=(total-overhead)/spc;
 if(clusters<4085||clusters>0x0ffffff5u-2u)return 0;
 kind=clusters<65525?16:32;
 if(kind==16){
  if(!ents||!le16(s+22)||(uint64_t)fs*256u<clusters+2u)return 0;
 }else{
  if(ents||le16(s+22)||le16(s+42)!=0||(le16(s+40)&0x80u)||(uint64_t)fs*128u<clusters+2u)return 0;
  rootcl=le32(s+44)&0x0fffffffu;if(rootcl<2||rootcl>=clusters+2)return 0;
 }
 f->base=base;f->total=total;f->fat_start=base+res;f->fat_size=fs;f->root_start=f->fat_start+fs*fats;
 f->root_sectors=root;f->data_start=base+overhead;f->clusters=clusters;f->root_cluster=rootcl;f->kind=kind;f->spc=spc;
 return 1;
}
int tos_fat_mount(TosFat *f,const TosBlockDevice *d){
 unsigned i;uint32_t base[4],count[4];uint8_t type[4];
 if(!f||!d||!d->read||!d->sectors)return TOS_FAT_BAD;
 memset(f,0,sizeof(*f));f->dev=*d;
 if(!read_sector(f,0))return TOS_FAT_IO;
 if(parse_bpb(f,0,d->sectors))return TOS_FAT_OK;
 if(!sig(f->sector))return TOS_FAT_BAD;
 for(i=0;i<4;++i){
  const uint8_t *p=f->sector+446+16*i;type[i]=p[4];base[i]=le32(p+8);count[i]=le32(p+12);
 }
 for(i=0;i<4;++i)if(type[i]==4||type[i]==6||type[i]==0x0b||type[i]==0x0c||type[i]==0x0e){
  if(!base[i]||!bounded(base[i],count[i],d->sectors))continue;
  if(!read_sector(f,base[i]))continue;
  if(parse_bpb(f,base[i],count[i]))return TOS_FAT_OK;
 }
 return TOS_FAT_BAD;
}
static int cluster_ok(const TosFat *f,uint32_t c){return c>=2&&c<f->clusters+2u;}
static uint32_t cluster_sector(const TosFat *f,uint32_t c){return f->data_start+(c-2u)*f->spc;}
/* EOC=0; bad/reserved=1; valid next >=2. */
static int follow(TosFat *f,uint32_t c,uint32_t *next){
 uint32_t offset,value,bytes=f->kind==16?2:4;
 if(!cluster_ok(f,c))return TOS_FAT_BAD;
 offset=c*bytes;if(offset/512>=f->fat_size||!read_sector(f,f->fat_start+offset/512))return TOS_FAT_IO;
 value=f->kind==16?le16(f->sector+offset%512):le32(f->sector+offset%512)&0x0fffffffu;
 if(value>=(f->kind==16?0xfff8u:0x0ffffff8u))*next=0;
 else if(value>=(f->kind==16?0xfff0u:0x0ffffff0u)||!cluster_ok(f,value))return TOS_FAT_BAD;
 else *next=value;
 return TOS_FAT_OK;
}
typedef struct {uint32_t first,size;} Entry;
/* 2 = end of directory, 1 = found, 0 = scan further. */
static int scan(TosFat *f,const char name[11],Entry *e){
 unsigned i;
 for(i=0;i<512;i+=32){
  const uint8_t *p=f->sector+i;
  if(!p[0])return 2;
  if(p[0]==0xe5||(p[11]&0x18u)||p[11]==0x0fu)continue;
  if(!memcmp(p,name,11)){
   e->first=le16(p+26);
   if(f->kind==32)e->first|=(uint32_t)(le16(p+20)&0x0fffu)<<16;
   e->size=le32(p+28);return 1;
  }
 }
 return 0;
}
static int find(TosFat *f,const char name[11],Entry *e){
 uint32_t c,seen[128],count=0,idx,lba,i;int r;
 if(f->kind==16){
  for(i=0;i<f->root_sectors;++i){
   if(!read_sector(f,f->root_start+i))return TOS_FAT_IO;
   r=scan(f,name,e);if(r)return r==1?TOS_FAT_OK:TOS_FAT_NOT_FOUND;
  }
 }else{
  c=f->root_cluster;
  while(c){
   if(!cluster_ok(f,c)||count==128)return TOS_FAT_BAD;
   for(idx=0;idx<count;++idx)if(seen[idx]==c)return TOS_FAT_BAD;
   seen[count++]=c;lba=cluster_sector(f,c);
   for(i=0;i<f->spc;++i){if(!read_sector(f,lba+i))return TOS_FAT_IO;r=scan(f,name,e);if(r)return r==1?TOS_FAT_OK:TOS_FAT_NOT_FOUND;}
   r=follow(f,c,&c);if(r<0)return r;
  }
 }
 return TOS_FAT_NOT_FOUND;
}
int tos_fat_read(TosFat *f,const char name[11],uint8_t *out,size_t cap,size_t *len){
 Entry e;uint32_t c,seen[16],count=0,i,n,done=0,j;int r;
 if(!f||!name||!out||!len||(f->kind!=16&&f->kind!=32))return TOS_FAT_BAD;
 *len=0;r=find(f,name,&e);if(r!=TOS_FAT_OK)return r;
 if(e.size>cap||e.size>TOS_CARD_FILE_MAX)return TOS_FAT_LARGE;
 if(!e.size){if(e.first)return TOS_FAT_BAD;return TOS_FAT_OK;}
 c=e.first;
 while(done<e.size){
  if(!cluster_ok(f,c)||count==16)return TOS_FAT_BAD;
  for(i=0;i<count;++i)if(seen[i]==c)return TOS_FAT_BAD;
  seen[count++]=c;
  for(i=0;i<f->spc&&done<e.size;++i){
   if(!read_sector(f,cluster_sector(f,c)+i))return TOS_FAT_IO;
   n=e.size-done<512?e.size-done:512;for(j=0;j<n;++j)out[done+j]=f->sector[j];done+=n;
  }
  r=follow(f,c,&c);if(r!=TOS_FAT_OK)return r;
  if(done<e.size&&!c)return TOS_FAT_BAD;
 }
 if(c)return TOS_FAT_BAD;
 *len=done;return TOS_FAT_OK;
}
