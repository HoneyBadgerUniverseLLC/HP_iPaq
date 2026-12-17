/* SPDX-License-Identifier: MIT */
#include "engine.h"
#include <string.h>
unsigned tg_states(const TG *g) {
 return g->mode==TG_WIRE?4:g->mode==TG_BRAIN?3:2;
}
void tg_clear(TG *g) {
 memset(g->cell,0,TG_N); memset(g->next,0,TG_N);
 g->generation=g->population=0;g->ax=TG_W/2;g->ay=TG_H/2;g->heading=0;
}
void tg_mode(TG *g,unsigned m) {if(m<TG_MODES){g->mode=m;tg_clear(g);}}
void tg_set(TG *g,int x,int y,unsigned v) {
 unsigned char *p;
 if(x<0||x>=TG_W||y<0||y>=TG_H||v>=tg_states(g))return;
 p=&g->cell[y*TG_W+x];
 if(!*p&&v)++g->population;
 if(*p&&!v)--g->population;
 *p=(unsigned char)v;
}
static unsigned get(const TG *g,int x,int y) {
 if(g->wrap){
 if(x<0)x=TG_W-1;else if(x>=TG_W)x=0;
 if(y<0)y=TG_H-1;else if(y>=TG_H)y=0;
 }else if(x<0||x>=TG_W||y<0||y>=TG_H)return 0;
 return g->cell[y*TG_W+x];
}
void tg_step(TG *g) {
 int x,y,dx,dy;unsigned n,s,v,target;unsigned long pop=0;
 if(g->mode==TG_ANT){
 s=g->cell[g->ay*TG_W+g->ax];
 g->heading=(g->heading+(s?3:1))&3;
 tg_set(g,g->ax,g->ay,!s);
 if(g->heading==0)g->ay=(g->ay+TG_H-1)%TG_H;
 if(g->heading==1)g->ax=(g->ax+1)%TG_W;
 if(g->heading==2)g->ay=(g->ay+1)%TG_H;
 if(g->heading==3)g->ax=(g->ax+TG_W-1)%TG_W;
 ++g->generation;return;
 }
 target=g->mode==TG_WIRE?2:1;
 for(y=0;y<TG_H;y++)for(x=0;x<TG_W;x++){
 n=0;s=g->cell[y*TG_W+x];
 for(dy=-1;dy<=1;dy++)for(dx=-1;dx<=1;dx++)
 if(dx||dy)n+=(get(g,x+dx,y+dy)==target);
 if(g->mode==TG_WIRE)v=s==2?3:s==3?1:s==1&&(n==1||n==2)?2:s;
 else if(g->mode==TG_BRAIN)v=s==1?2:s==2?0:n==2?1:0;
 else v=s?(n==2||n==3):(n==3||(g->mode==TG_HIGH&&n==6));
 g->next[y*TG_W+x]=(unsigned char)v;if(v)++pop;
 }
 memcpy(g->cell,g->next,TG_N);g->population=pop;++g->generation;
}
void tg_random(TG *g,unsigned long seed){
 int x,y;tg_clear(g);if(!seed)seed=1;
 for(y=0;y<TG_H;y++)for(x=0;x<TG_W;x++){
 seed=(1664525UL*seed+1013904223UL)&0xffffffffUL;
 if((seed>>24)<64)tg_set(g,x,y,1);
 }
}
void tg_pattern(TG *g,unsigned p){
 int x=TG_W/2,y=TG_H/2,i,j;
 tg_clear(g);
 if(p==3){tg_mode(g,TG_WIRE);
 for(i=-8;i<=8;i++){j=8-(i<0?-i:i);tg_set(g,x+i,y+j,1);tg_set(g,x+i,y-j,1);}
 tg_set(g,x-8,y,2);tg_set(g,x-7,y+1,3);return;}
 if(g->mode!=TG_LIFE&&g->mode!=TG_HIGH)tg_mode(g,TG_LIFE);
 if(p==0){tg_set(g,x,y-1,1);tg_set(g,x+1,y,1);tg_set(g,x-1,y+1,1);tg_set(g,x,y+1,1);tg_set(g,x+1,y+1,1);}
 else if(p==1){for(i=-1;i<=1;i++)tg_set(g,x+i,y,1);}
 else {tg_set(g,x,y,1);tg_set(g,x+1,y,1);tg_set(g,x,y+1,1);tg_set(g,x+1,y+1,1);}
}
