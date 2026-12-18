/* SPDX-License-Identifier: MIT */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "view.h"
#include <string.h>

#define TIMER_ID 1
static Appliance app;
static uint16_t pixels[SCREEN_W*SCREEN_H];
static unsigned char dib[SCREEN_W*SCREEN_H*3];
static BITMAPINFO bitmap;
static int dragging;
static CeView viewport;
static const WCHAR classname[]=L"TesseraGridCE4";

static void layout(HWND h){
 RECT r;GetClientRect(h,&r);viewport=ce_view(r.right,r.bottom);
}
static void redraw(HWND h){InvalidateRect(h,NULL,FALSE);}
/* Never clear any pixel covered by the next frame. The completed DIB is
   blitted once; only letterbox margins are painted separately. */
static void fill_margins(HDC dc,RECT rc){
 RECT r; HBRUSH brush=(HBRUSH)GetStockObject(BLACK_BRUSH);
 if(viewport.w<=0||viewport.h<=0){FillRect(dc,&rc,brush);return;}
 r=rc;r.right=viewport.x;if(r.right>r.left)FillRect(dc,&r,brush);
 r=rc;r.left=viewport.x+viewport.w;if(r.right>r.left)FillRect(dc,&r,brush);
 r.left=viewport.x;r.right=viewport.x+viewport.w;
 r.top=rc.top;r.bottom=viewport.y;if(r.bottom>r.top)FillRect(dc,&r,brush);
 r.top=viewport.y+viewport.h;r.bottom=rc.bottom;if(r.bottom>r.top)FillRect(dc,&r,brush);
}
static void paint(HWND h){
 PAINTSTRUCT ps; HDC dc; RECT rc; int result=1;
 appliance_draw(&app,pixels);
 ce_bgr24(pixels,dib);
 dc=BeginPaint(h,&ps);
 GetClientRect(h,&rc);fill_margins(dc,rc);
 if(viewport.w>0&&viewport.h>0)
  result=StretchDIBits(dc,viewport.x,viewport.y,viewport.w,
   viewport.h,0,0,SCREEN_W,SCREEN_H,dib,&bitmap,DIB_RGB_COLORS,SRCCOPY);
 EndPaint(h,&ps);
 if(result==0||result==(int)GDI_ERROR)PostMessageW(h,WM_APP+1,0,0);
}
static void release(HWND h){
 if(dragging){dragging=0;appliance_touch(&app,0,0,0);if(GetCapture()==h)ReleaseCapture();}
}
static void touch(HWND h,LPARAM l,int begin){
 int x=(short)LOWORD(l),y=(short)HIWORD(l);
 if(!ce_point(viewport,x,y,&x,&y))return;
 if(begin&&x>=192&&y<24){DestroyWindow(h);return;}
 if(begin){dragging=1;SetCapture(h);}
 if(dragging&&appliance_touch(&app,x,y,1))redraw(h);
}
static LRESULT CALLBACK wndproc(HWND h,UINT m,WPARAM w,LPARAM l){
 char key=0;
 switch(m){
 case WM_CREATE:
  appliance_init(&app);
  bitmap.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
  bitmap.bmiHeader.biWidth=SCREEN_W;bitmap.bmiHeader.biHeight=SCREEN_H;
  bitmap.bmiHeader.biPlanes=1;bitmap.bmiHeader.biBitCount=24;
  bitmap.bmiHeader.biCompression=BI_RGB;
  layout(h);
  if(!SetTimer(h,TIMER_ID,25,NULL))return -1;
  return 0;
 case WM_SIZE:layout(h);redraw(h);return 0;
 case WM_PAINT:paint(h);return 0;
 case WM_ERASEBKGND:return 1;
 case WM_TIMER:if(w==TIMER_ID&&appliance_tick(&app,(uint32_t)GetTickCount()*1000u))redraw(h);return 0;
 case WM_LBUTTONDOWN:touch(h,l,1);return 0;
 case WM_MOUSEMOVE:if(dragging)touch(h,l,0);return 0;
 case WM_LBUTTONUP:release(h);return 0;
 case WM_CAPTURECHANGED:dragging=0;appliance_touch(&app,0,0,0);return 0;
 case WM_ACTIVATE:if(LOWORD(w)==WA_INACTIVE){release(h);app.running=0;redraw(h);}return 0;
 case WM_KEYDOWN:
  switch(w){case VK_LEFT:key='a';break;case VK_RIGHT:key='d';break;
  case VK_UP:key='w';break;case VK_DOWN:key='x';break;case VK_RETURN:key='e';break;
  case VK_ESCAPE:DestroyWindow(h);return 0;default:break;}
  if(key){appliance_action(&app,key);redraw(h);return 0;}break;
 case WM_CHAR:
  if(w>='A'&&w<='Z')w+=32;
  if(w<128){appliance_action(&app,(char)w);redraw(h);}return 0;
 case WM_APP+1:MessageBoxW(h,L"Display format not supported.",L"TesseraGrid",MB_OK|MB_ICONEXCLAMATION);DestroyWindow(h);return 0;
 case WM_CLOSE:DestroyWindow(h);return 0;
 case WM_DESTROY:KillTimer(h,TIMER_ID);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPWSTR cmd,int show){
 WNDCLASSW wc;HWND h;MSG msg;RECT work;int r;
 (void)prev;(void)cmd;(void)show;
 h=FindWindowW(classname,NULL);if(h){SetForegroundWindow(h);return 0;}
 memset(&wc,0,sizeof(wc));wc.lpfnWndProc=wndproc;wc.hInstance=inst;
 wc.lpszClassName=classname;wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
 if(!RegisterClassW(&wc))return 1;
 if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0)){
  work.left=work.top=0;work.right=GetSystemMetrics(SM_CXSCREEN);work.bottom=GetSystemMetrics(SM_CYSCREEN);
 }
 h=CreateWindowExW(0,classname,L"TesseraGrid",WS_POPUP|WS_VISIBLE,work.left,work.top,
    work.right-work.left,work.bottom-work.top,NULL,NULL,inst,NULL);
 if(!h)return 2;
 ShowWindow(h,SW_SHOW);UpdateWindow(h);
 while((r=GetMessageW(&msg,NULL,0,0))>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 return r<0?3:(int)msg.wParam;
}
