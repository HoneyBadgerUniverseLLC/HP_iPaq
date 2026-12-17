/* SPDX-License-Identifier: MIT */
#include "appliance.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static char interchange[TG_RLE_CAP];
static uint8_t snapshot[TG_SNAPSHOT_SIZE];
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
 {
  const unsigned pop[]={5,3,4,32,6,8,5,7,7,9,48,36};
  unsigned j;
  for(i=0;i<tg_catalog_count();++i){
   tg_mode(&g,TG_LIFE);
   assert(tg_catalog_load(&g,i));
   if(g.population!=pop[i]){fprintf(stderr,"pattern %s population %lu expected %u\n",tg_catalog_name(i),g.population,pop[i]);return 1;}
   if(i!=3){
    size_t n=tg_rle_export(&g,interchange,sizeof interchange);assert(n>0);
    assert(tg_rle_import(&h,interchange,n));assert(h.mode==g.mode&&!memcmp(h.cell,g.cell,TG_N));
   }
  }
  tg_catalog_load(&g,10);h=g;for(i=0;i<3;++i)tg_step(&g);assert(!memcmp(g.cell,h.cell,TG_N));
  tg_mode(&g,TG_LIFE);tg_catalog_load(&g,4);h=g;tg_step(&g);tg_step(&g);assert(!memcmp(g.cell,h.cell,TG_N));
  tg_mode(&g,TG_HIGH);tg_random(&g,42);for(i=0;i<10;++i)tg_step(&g);
  h=g;assert(tg_snapshot_encode(&g,snapshot));tg_clear(&g);
  assert(tg_snapshot_decode(&g,snapshot,sizeof snapshot));assert(g.generation==h.generation&&g.population==h.population&&g.mode==h.mode&&g.wrap==h.wrap&&!memcmp(g.cell,h.cell,TG_N));
  snapshot[23]^=1;assert(!tg_snapshot_decode(&g,snapshot,sizeof snapshot)&&!memcmp(g.cell,h.cell,TG_N));
  assert(!tg_snapshot_decode(&g,snapshot,sizeof snapshot-1));
  {
   const char *bad[]={"x=49,y=2\n2o!", "x=3,y=2\n4o!", "x=3,y=2\n3o$3o$o!", "x=3,y=2\n0o!", "x=3,y=2,rule=B2/S4\no!", "x=3,y=2\n3o", "x=3,y=2\n3o!x"};
   for(j=0;j<sizeof bad/sizeof bad[0];++j){assert(!tg_rle_import(&g,bad[j],strlen(bad[j])));assert(g.mode==h.mode&&!memcmp(g.cell,h.cell,TG_N));}
  }
  for(i=0;i<TG_MODES;++i){
   tg_mode(&g,i);tg_random(&g,456+i);tg_step(&g);assert(tg_snapshot_encode(&g,snapshot));h=g;
   tg_clear(&g);assert(tg_snapshot_decode(&g,snapshot,sizeof snapshot));assert(g.generation==h.generation&&g.population==h.population&&!memcmp(g.cell,h.cell,TG_N));
  }
  appliance_init(&a);appliance_action(&a,'v');assert(a.has_slot);appliance_action(&a,'c');assert(a.grid.population==0);appliance_action(&a,'o');assert(a.grid.population==5);
  appliance_action(&a,'c');appliance_action(&a,'l');assert(a.grid.population==5);
  appliance_action(&a,'c');appliance_touch(&a,GRID_X,GRID_Y,1);appliance_touch(&a,GRID_X+20,GRID_Y,1);appliance_touch(&a,0,0,0);assert(a.grid.population==6);
  appliance_action(&a,'o');assert(a.grid.population==0);
  appliance_action(&a,'h');assert(a.page==1);appliance_touch(&a,70,268,1);assert(a.has_slot);appliance_touch(&a,0,0,0);
  assert(appliance_import_rle(&a,"x=2,y=2,rule=B36/S23\n2o$2o!",strlen("x=2,y=2,rule=B36/S23\n2o$2o!")));assert(a.grid.mode==TG_HIGH&&a.grid.population==4);
  puts("PASS 12 catalog patterns, oscillators, RLE round trips/rejection, 5-rule snapshot/CRC, undo, RAM save, continuous stylus stroke");
 }
 printf("PASS five rules, patterns, wrap, touch/drag, buttons, timer, framebuffer bounds; state=%zu bytes\n",sizeof a);
 return 0;
}
