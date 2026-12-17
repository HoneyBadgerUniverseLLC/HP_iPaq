/* SPDX-License-Identifier: MIT */
#include <stddef.h>
void *memset(void *dst,int v,size_t n){unsigned char *p=dst;while(n--)*p++=(unsigned char)v;return dst;}
void *memcpy(void *dst,const void *src,size_t n){unsigned char *p=dst;const unsigned char *q=src;while(n--)*p++=*q++;return dst;}
size_t strlen(const char *s){size_t n=0;while(s[n])++n;return n;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *p=a,*q=b;while(n--){if(*p!=*q)return *p-*q;++p;++q;}return 0;}
