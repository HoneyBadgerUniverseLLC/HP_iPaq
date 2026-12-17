/* SPDX-License-Identifier: MIT */
#include "appliance.h"
#include <string.h>

#define RGB(r,g,b) ((uint16_t)((((r)&248)<<8)|(((g)&252)<<3)|((b)>>3)))
static const uint16_t bg=RGB(234,239,235),
 ink=RGB(31,51,48), teal=RGB(0,112,103), dark=RGB(13,36,34),
 soft=RGB(194,217,207), border=RGB(116,147,135), accent=RGB(255,204,91);
static const uint16_t states[]={RGB(13,36,34),RGB(91,220,152),
 RGB(255,201,79),RGB(231,103,111)};
static const char *const names[]={"LIFE","HIGHLIFE","BRIAN'S BRAIN","WIREWORLD","LANGTON'S ANT"};
static const unsigned interval[]={500000,200000,100000,50000};
static const char *const rates[]={"0.5 S","0.2 S","0.1 S","0.05 S"};
static const char buttons[]={' ','n','r','c','m','p','s','b'};
static const char *const labels[]={"RUN","STEP","RAND","CLR","RULE","SEED","RATE","WRAP"};
/* Original 5x7 row bitmap glyphs, ASCII uppercase and digits. */
static const unsigned char letters[26][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
static const unsigned char numbers[10][7]={
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14}};
static unsigned row(char c,unsigned y){
 if(c>='A'&&c<='Z')return letters[c-'A'][y];
 if(c>='0'&&c<='9')return numbers[c-'0'][y];
 if(c=='/')return 1u<<(y*5/7);
 if(c=='.')return y==6?4:0;
 if(c=='-')return y==3?14:0;
 if(c=='\'')return y<2?4:0;
 if(c==':')return (y==2||y==5)?4:0;
 return 0;
}
static void rect(uint16_t *f,int x,int y,int w,int h,uint16_t color){
 int i,j;
 if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
 if(x+w>SCREEN_W)w=SCREEN_W-x;
 if(y+h>SCREEN_H)h=SCREEN_H-y;
 if(w<=0||h<=0)return;
 for(j=y;j<y+h;++j)for(i=x;i<x+w;++i)f[j*SCREEN_W+i]=color;
}
static void text(uint16_t *f,int x,int y,const char *s,int scale,uint16_t color){
 unsigned i,j;
 while(*s){
  for(j=0;j<7;++j){unsigned bits=row(*s,j);
   for(i=0;i<5;++i)if(bits&(1u<<(4-i)))rect(f,x+i*scale,y+j*scale,scale,scale,color);
  }
  ++s;x+=6*scale;
 }
}
static unsigned length(const char *s){unsigned n=0;while(*s++)++n;return n;}
static void number(uint16_t *f,int x,int y,unsigned long v){
 char tmp[12],num[12];unsigned n=0,i;
 do{tmp[n++]=(char)('0'+v%10);v/=10;}while(v&&n<sizeof(tmp)-1);
 for(i=0;i<n;++i)num[i]=tmp[n-i-1];num[n]=0;
 text(f,x,y,num,1,ink);
}
void appliance_init(Appliance *a){
 memset(a,0,sizeof(*a));a->grid.wrap=1;a->rate=1;a->rng=12345;
 a->cx=TG_W/2;a->cy=TG_H/2;tg_mode(&a->grid,TG_LIFE);tg_pattern(&a->grid,0);a->pattern=1;
}
void appliance_action(Appliance *a,char key){
 unsigned v;
 switch(key){
 case ' ':a->running=!a->running;break;
 case 'n':a->running=0;tg_step(&a->grid);break;
 case 'r':a->running=0;a->rng=a->rng*1664525u+1013904223u;tg_random(&a->grid,a->rng);break;
 case 'c':a->running=0;tg_clear(&a->grid);break;
 case 'm':a->running=0;tg_mode(&a->grid,(a->grid.mode+1)%TG_MODES);break;
 case 'p':a->running=0;tg_pattern(&a->grid,a->pattern);a->pattern=(a->pattern+1)%4;break;
 case 's':a->rate=(a->rate+1)%4;break;
 case 'b':a->grid.wrap=!a->grid.wrap;break;
 case 'a':if(a->cx)a->cx--;break;
 case 'd':if(a->cx+1<TG_W)a->cx++;break;
 case 'w':if(a->cy)a->cy--;break;
 case 'x':if(a->cy+1<TG_H)a->cy++;break;
 case 'e':a->running=0;v=a->grid.cell[a->cy*TG_W+a->cx];tg_set(&a->grid,a->cx,a->cy,(v+1)%tg_states(&a->grid));break;
 default:break;
 }
}
int appliance_tick(Appliance *a,uint32_t us){
 if(!a->running){a->last_us=us;return 0;}
 if((uint32_t)(us-a->last_us)<interval[a->rate])return 0;
 a->last_us=us;tg_step(&a->grid);return 1;
}
int appliance_touch(Appliance *a,int x,int y,unsigned pressed){
 unsigned i,cell;
 if(!pressed){a->painting=0;return 0;}
 if(x>=GRID_X&&x<GRID_X+TG_W*CELL&&y>=GRID_Y&&y<GRID_Y+TG_H*CELL){
  a->cx=(x-GRID_X)/CELL;a->cy=(y-GRID_Y)/CELL;cell=a->cy*TG_W+a->cx;
  if(a->painting!=1){if(a->painting==2)return 0;a->running=0;
   a->brush=(a->grid.cell[cell]+1)%tg_states(&a->grid);a->painting=1;}
  tg_set(&a->grid,a->cx,a->cy,a->brush);return 1;
 }
 if(!a->painting&&x>=2&&x<238&&y>=264&&y<316){
  i=(unsigned)(y-264)/26*4+(unsigned)(x-2)/59;
  if(i<8){appliance_action(a,buttons[i]);a->painting=2;return 1;}
 }
 return 0;
}
void appliance_draw(const Appliance *a,uint16_t *f){
 unsigned x,y,k,i;int bx,by;const char *label;
 rect(f,0,0,SCREEN_W,SCREEN_H,bg);
 rect(f,0,0,SCREEN_W,24,teal);text(f,10,5,"TESSERA/OS",2,RGB(255,255,255));
 text(f,24,27,names[a->grid.mode],1,ink);
 rect(f,GRID_X-2,GRID_Y-2,TG_W*CELL+4,TG_H*CELL+4,border);
 rect(f,GRID_X,GRID_Y,TG_W*CELL,TG_H*CELL,dark);
 for(y=0;y<TG_H;++y)for(x=0;x<TG_W;++x){
  k=a->grid.cell[y*TG_W+x];
  if(k)rect(f,GRID_X+x*CELL,GRID_Y+y*CELL,CELL-1,CELL-1,states[k]);
 }
 if(a->grid.mode==TG_ANT)rect(f,GRID_X+a->grid.ax*CELL,GRID_Y+a->grid.ay*CELL,CELL,CELL,accent);
 bx=GRID_X+a->cx*CELL;by=GRID_Y+a->cy*CELL;
 rect(f,bx,by,CELL,1,accent);rect(f,bx,by+CELL-1,CELL,1,accent);
 rect(f,bx,by,1,CELL,accent);rect(f,bx+CELL-1,by,1,CELL,accent);
 text(f,8,234,"GEN:",1,ink);number(f,34,234,a->grid.generation);
 text(f,128,234,"POP:",1,ink);number(f,154,234,a->grid.population);
 text(f,8,247,a->running?"RUNNING":"PAUSED",1,teal);
 text(f,77,247,rates[a->rate],1,ink);
 text(f,148,247,a->grid.mode==TG_ANT||a->grid.wrap?"WRAP":"FIXED",1,ink);
 for(i=0;i<8;++i){
  bx=2+(int)(i%4)*59;by=264+(int)(i/4)*26;
  label=i==0&&a->running?"STOP":labels[i];
  rect(f,bx,by,56,23,i==0?teal:soft);
  text(f,bx+(56-12*(int)length(label))/2,by+4,label,2,i==0?RGB(255,255,255):ink);
 }
}
