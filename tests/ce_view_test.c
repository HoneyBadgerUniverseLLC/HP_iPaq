/* SPDX-License-Identifier: MIT */
#include "view.h"
#include <assert.h>
#include <stdio.h>
static uint16_t pixels[SCREEN_W*SCREEN_H];
static unsigned char dib[SCREEN_W*SCREEN_H*3];
int main(void){
 CeView v=ce_view(240,320);int x,y;
 assert(v.x==0&&v.y==0&&v.w==240&&v.h==320);
 v=ce_view(240,268);assert(v.w==201&&v.h==268&&v.x==19);
 assert(ce_point(v,v.x,v.y,&x,&y)&&x==0&&y==0);
 assert(ce_point(v,v.x+v.w-1,v.y+v.h-1,&x,&y)&&x==238&&y==318);
 assert(!ce_point(v,v.x-1,v.y,&x,&y));
 assert(!ce_point(v,v.x+v.w,v.y,&x,&y));
 assert(!ce_point(ce_view(0,0),0,0,&x,&y));
 pixels[0]=0xf800;pixels[SCREEN_W*(SCREEN_H-1)]=0x07e0;
 pixels[SCREEN_W*(SCREEN_H-1)+1]=0x001f;
 ce_bgr24(pixels,dib);
 assert(dib[0]==0&&dib[1]==255&&dib[2]==0);
 assert(dib[3]==255&&dib[4]==0&&dib[5]==0);
 assert(dib[3*SCREEN_W*(SCREEN_H-1)]==0&&dib[3*SCREEN_W*(SCREEN_H-1)+2]==255);
 puts("PASS CE viewport, stylus coordinate bounds and RGB565 to bottom-up BGR24");
 return 0;
}
