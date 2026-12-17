/* SPDX-License-Identifier: MIT */
#include "appliance.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static struct {uint16_t left;uint16_t pixel[SCREEN_W*SCREEN_H];uint16_t right;} surface;
int main(void){
 Appliance a;TG g,h;unsigned i;
 memset(&g,0,sizeof g);memset(&h,0,sizeof h);
 tg_pattern(&g,2);tg_step(&g);assert(g.population==4&&g.generation==1);
 tg_pattern(&g,1);tg_step(&g);assert(g.population==3&&g.cell[(TG_H/2-1)*TG_W+TG_W/2]&&g.cell[(TG_H/2+1)*TG_W+TG_W/2]);
 tg_pattern(&g,0);memcpy(h.cell,g.cell,TG_N);for(i=0;i<4;i++)tg_step(&g);
 assert(g.population==5);for(i=0;i<TG_N-TG_W-1;i++)if(h.cell[i])assert(g.cell[i+TG_W+1]);
 tg_clear(&g);g.wrap=1;tg_set(&g,TG_W-1,0,1);tg_set(&g,0,0,1);tg_set(&g,1,0,1);tg_step(&g);assert(g.cell[(TG_H-1)*TG_W]);
 tg_clear(&g);g.wrap=0;tg_set(&g,TG_W-1,0,1);tg_set(&g,0,0,1);tg_set(&g,1,0,1);tg_step(&g);assert(!g.population);
 tg_mode(&g,TG_HIGH);tg_set(&g,10,10,1);tg_set(&g,11,10,1);tg_set(&g,12,10,1);tg_set(&g,10,11,1);tg_set(&g,12,11,1);tg_set(&g,10,12,1);tg_step(&g);assert(g.cell[11*TG_W+11]);
 tg_mode(&g,TG_BRAIN);tg_set(&g,10,10,1);tg_set(&g,11,10,1);tg_step(&g);assert(g.cell[10*TG_W+10]==2&&g.cell[9*TG_W+10]==1);
 tg_pattern(&g,3);for(i=0;i<32;i++)tg_step(&g);assert(g.population==32&&g.cell[(TG_H/2)*TG_W+TG_W/2-8]==2);
 tg_mode(&g,TG_ANT);tg_step(&g);assert(g.ax==TG_W/2+1&&g.ay==TG_H/2&&g.population==1);
 tg_mode(&g,TG_LIFE);tg_random(&g,123);tg_random(&h,123);assert(!memcmp(g.cell,h.cell,TG_N));
 appliance_init(&a);assert(a.grid.population==5&&!a.running);
 appliance_action(&a,'n');assert(a.grid.generation==1);
 appliance_action(&a,'c');assert(a.grid.population==0);
 assert(appliance_touch(&a,GRID_X+4,GRID_Y+4,1));assert(a.grid.population==1);
 assert(appliance_touch(&a,GRID_X+8,GRID_Y+4,1));assert(a.grid.population==2);
 appliance_touch(&a,0,0,0);appliance_touch(&a,10,270,1);assert(a.running);
 assert(appliance_tick(&a,200000));assert(a.grid.generation==1);
 appliance_touch(&a,10,270,1);assert(a.running);appliance_touch(&a,10,270,0);
 appliance_touch(&a,10,270,1);assert(!a.running);
 surface.left=0xdead;surface.right=0xbeef;appliance_draw(&a,surface.pixel);
 assert(surface.left==0xdead&&surface.right==0xbeef);
 assert(surface.pixel[0]!=surface.pixel[(GRID_Y+2)*SCREEN_W+GRID_X+2]);
 printf("PASS five rules, patterns, wrap, touch/drag, buttons, timer, framebuffer bounds; state=%zu bytes\n",sizeof a);
 return 0;
}
