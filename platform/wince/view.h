/* SPDX-License-Identifier: MIT */
#ifndef TG_CE_VIEW_H
#define TG_CE_VIEW_H
#include <stdint.h>
#include "appliance.h"
typedef struct {int x,y,w,h;} CeView;
CeView ce_view(int w,int h);
int ce_point(CeView v,int x,int y,int *sx,int *sy);
void ce_bgr24(const uint16_t *src,unsigned char *dst);
#endif
