/* SPDX-License-Identifier: MIT */
#include "patterns.h"
#include <string.h>
typedef struct {const char *p,*end;} Reader;
static int ws(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
static void skip(Reader *r){while(r->p<r->end&&ws(*r->p))++r->p;}
static int match(Reader *r,char c){skip(r);if(r->p==r->end||*r->p!=c)return 0;++r->p;return 1;}
static int decimal(Reader *r,unsigned *v){
 unsigned n=0;int any=0;skip(r);
 while(r->p<r->end&&*r->p>='0'&&*r->p<='9'){
  unsigned d=(unsigned)(*r->p++-'0');
  if(n>10000)return 0;
  n=n*10+d;any=1;
 }
 *v=n;return any;
}
static int rule(Reader *r,unsigned *m){
 const char *p;size_t n;
 skip(r);p=r->p;while(r->p<r->end&&*r->p!='\r'&&*r->p!='\n')++r->p;
 n=(size_t)(r->p-p);while(n&&ws(p[n-1]))--n;
 if(n==6&&!memcmp(p,"B3/S23",6)){*m=TG_LIFE;return 1;}
 if(n==7&&!memcmp(p,"B36/S23",7)){*m=TG_HIGH;return 1;}
 return 0;
}
int tg_rle_import(TG *g,const char *t,size_t len){
 Reader r;TG tmp;unsigned w,h,mode=TG_LIFE,x=0,y=0,n,v,ox,oy,i;char c;
 if(!g||!t||!len||len>TG_RLE_CAP)return 0;
 r.p=t;r.end=t+len;skip(&r);
 while(r.p<r.end&&*r.p=='#'){while(r.p<r.end&&*r.p!='\n')++r.p;skip(&r);}
 if(!match(&r,'x')||!match(&r,'=')||!decimal(&r,&w)||!match(&r,',')||
    !match(&r,'y')||!match(&r,'=')||!decimal(&r,&h)||w<1||h<1||w>TG_W||h>TG_H)return 0;
 while(r.p<r.end&&(*r.p==' '||*r.p=='\t'))++r.p;
 if(r.p<r.end&&*r.p==','){
  ++r.p;skip(&r);
  if((size_t)(r.end-r.p)<4||memcmp(r.p,"rule",4))return 0;
  r.p+=4;if(!match(&r,'=')||!rule(&r,&mode))return 0;
 }
 if(r.p==r.end||(*r.p!='\r'&&*r.p!='\n'))return 0;
 memset(&tmp,0,sizeof tmp);tmp.wrap=g->wrap;tg_mode(&tmp,mode);ox=(TG_W-w)/2;oy=(TG_H-h)/2;
 for(;;){
  skip(&r);if(r.p==r.end)return 0;
  n=1;
  if(*r.p>='0'&&*r.p<='9'){if(!decimal(&r,&n)||n==0||n>TG_W+TG_H)return 0;skip(&r);if(r.p==r.end)return 0;}
  c=*r.p++;
  if(c=='!'){if(n!=1)return 0;skip(&r);if(r.p!=r.end)return 0;*g=tmp;return 1;}
  if(c=='$'){if(n>h-y)return 0;y+=n;x=0;continue;}
  if(c!='b'&&c!='o')return 0;
  if(y>=h||n>w-x)return 0;
  v=c=='o';
  if(v)for(i=0;i<n;++i)tg_set(&tmp,(int)(ox+x+i),(int)(oy+y),1);
  x+=n;
 }
}
typedef struct {char *s;size_t n,cap;int ok;} Writer;
static void out(Writer *w,char c){if(w->n+1>=w->cap){w->ok=0;return;}w->s[w->n++]=c;}
static void str(Writer *w,const char *s){while(*s)out(w,*s++);}
static void num(Writer *w,unsigned n){char s[12];unsigned i=0;do{s[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)out(w,s[--i]);}
size_t tg_rle_export(const TG *g,char *s,size_t cap){
 Writer w;unsigned x,y,end,j,v,n;
 if(!g||!s||!cap||(g->mode!=TG_LIFE&&g->mode!=TG_HIGH))return 0;
 w.s=s;w.n=0;w.cap=cap;w.ok=1;
 str(&w,"x = ");num(&w,TG_W);str(&w,", y = ");num(&w,TG_H);
 str(&w,g->mode==TG_HIGH?", rule = B36/S23\n":", rule = B3/S23\n");
 for(y=0;y<TG_H;++y){
  end=0;for(x=0;x<TG_W;++x)if(g->cell[y*TG_W+x])end=x+1;
  if(end==0){if(y+1<TG_H)str(&w,"$\n");continue;}
  for(x=0;x<end;x=j){
   v=g->cell[y*TG_W+x];j=x+1;while(j<end&&g->cell[y*TG_W+j]==v)++j;
   n=j-x;if(n>1)num(&w,n);out(&w,v?'o':'b');
  }
  if(y+1<TG_H)str(&w,"$\n");
 }
 str(&w,"!\n");if(!w.ok)return 0;s[w.n]=0;return w.n;
}
static const struct {const char *name,*rle;} catalog[]={
 {"GLIDER","x=3,y=3\nbob$2bo$3o!"},
 {"BLINKER","x=3,y=1\n3o!"},
 {"BLOCK","x=2,y=2\n2o$2o!"},
 {"WIRE CLOCK",0},
 {"TOAD","x=4,y=2\nb3o$3o!"},
 {"BEACON","x=4,y=4\n2o$2o$2b2o$2b2o!"},
 {"R PENTOMINO","x=3,y=3\nb2o$2o$bo!"},
 {"ACORN","x=7,y=3\nbo$3bo$2o2b3o!"},
 {"DIEHARD","x=8,y=3\n6bo$2o$bo3b3o!"},
 {"LWSS","x=5,y=4\nbo2bo$o$o3bo$4o!"},
 {"PULSAR","x=13,y=13\n2b3o3b3o2$o4bobo4bo$o4bobo4bo$o4bobo4bo$2b3o3b3o2$2b3o3b3o$o4bobo4bo$o4bobo4bo$o4bobo4bo2$2b3o3b3o!"},
 {"GOSPER GUN","x=36,y=9\n24bo$22bobo$12b2o6b2o12b2o$11bo3bo4b2o12b2o$2o8bo5bo3b2o$2o8bo3bob2o4bobo$10bo5bo7bo$11bo3bo$12b2o!"}
};
unsigned tg_catalog_count(void){return sizeof catalog/sizeof catalog[0];}
const char *tg_catalog_name(unsigned i){return i<tg_catalog_count()?catalog[i].name:"CUSTOM";}
int tg_catalog_load(TG *g,unsigned i){
 const char *s;unsigned old=g->mode;if(i>=tg_catalog_count())return 0;s=catalog[i].rle;
 if(!s){tg_pattern(g,3);return 1;}if(!tg_rle_import(g,s,strlen(s)))return 0;
 if(old==TG_HIGH)g->mode=TG_HIGH;
 return 1;
}
static uint32_t crc(const uint8_t *p,size_t n){
 uint32_t v=0xffffffffu;unsigned i;while(n--){v^=*p++;for(i=0;i<8;++i)v=(v>>1)^((0u-(v&1u))&0xedb88320u);}return ~v;
}
static void wr32(uint8_t *p,uint32_t n){unsigned i;for(i=0;i<4;++i)p[i]=(uint8_t)(n>>(8*i));}
static uint32_t rd32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
int tg_snapshot_encode(const TG *g,uint8_t outbuf[TG_SNAPSHOT_SIZE]){
 unsigned i;if(!g||!outbuf||g->mode>=TG_MODES||g->wrap>1||g->ax>=TG_W||g->ay>=TG_H||g->heading>3||g->generation>0xffffffffUL)return 0;
 for(i=0;i<TG_N;++i)if(g->cell[i]>=tg_states(g))return 0;
 memset(outbuf,0,TG_SNAPSHOT_SIZE);
 memcpy(outbuf,"TOS1",4);outbuf[4]=1;outbuf[5]=TG_W;outbuf[6]=TG_H;
 outbuf[7]=(uint8_t)g->mode;outbuf[8]=(uint8_t)g->wrap;outbuf[9]=(uint8_t)g->ax;
 outbuf[10]=(uint8_t)g->ay;outbuf[11]=(uint8_t)g->heading;wr32(outbuf+12,(uint32_t)g->generation);
 memcpy(outbuf+20,g->cell,TG_N);wr32(outbuf+20+TG_N,crc(outbuf,20+TG_N));return 1;
}
int tg_snapshot_decode(TG *g,const uint8_t *in,size_t len){
 TG tmp;unsigned i;
 if(!g||!in||len!=TG_SNAPSHOT_SIZE||memcmp(in,"TOS1",4)||in[4]!=1||in[5]!=TG_W||in[6]!=TG_H||
    in[7]>=TG_MODES||in[8]>1||in[9]>=TG_W||in[10]>=TG_H||in[11]>3||rd32(in+16)!=0||
    rd32(in+20+TG_N)!=crc(in,20+TG_N))return 0;
 memset(&tmp,0,sizeof tmp);tmp.wrap=in[8];tg_mode(&tmp,in[7]);tmp.ax=in[9];tmp.ay=in[10];tmp.heading=in[11];tmp.generation=rd32(in+12);
 for(i=0;i<TG_N;++i){if(in[20+i]>=tg_states(&tmp))return 0;tmp.cell[i]=in[20+i];tmp.population+=!!tmp.cell[i];}
 *g=tmp;return 1;
}
