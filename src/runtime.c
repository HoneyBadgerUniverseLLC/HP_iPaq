/* SPDX-License-Identifier: MIT */
#include <stddef.h>
void *memset(void *dst,int v,size_t n){unsigned char *p=dst;while(n--)*p++=(unsigned char)v;return dst;}
void *memcpy(void *dst,const void *src,size_t n){unsigned char *p=dst;const unsigned char *q=src;while(n--)*p++=*q++;return dst;}
