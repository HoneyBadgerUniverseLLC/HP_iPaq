/* SPDX-License-Identifier: MIT */
#include "view.h"
CeView ce_view(int w,int h){
 CeView v={0,0,0,0};int a=w,b=h;
 if(w<=0||h<=0||w>32767||h>32767)return v;
 if(w*SCREEN_H>h*SCREEN_W)a=h*SCREEN_W/SCREEN_H;
 else b=w*SCREEN_H/SCREEN_W;
 v.x=(w-a)/2;v.y=(h-b)/2;v.w=a;v.h=b;return v;
}
int ce_point(CeView v,int x,int y,int *sx,int *sy){
 if(v.w<=0||v.h<=0||x<v.x||y<v.y||x>=v.x+v.w||y>=v.y+v.h)return 0;
 *sx=(x-v.x)*SCREEN_W/v.w;*sy=(y-v.y)*SCREEN_H/v.h;return 1;
}
void ce_bgr24(const uint16_t *src,unsigned char *dst){
 unsigned x,y;uint16_t p;unsigned char *q;
 for(y=0;y<SCREEN_H;y++)for(x=0;x<SCREEN_W;x++){
  p=src[y*SCREEN_W+x];q=dst+((SCREEN_H-1-y)*SCREEN_W+x)*3;
  q[0]=(unsigned char)((p&31)*255/31);
  q[1]=(unsigned char)(((p>>5)&63)*255/63);
  q[2]=(unsigned char)(((p>>11)&31)*255/31);
 }
}
