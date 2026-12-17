/* SPDX-License-Identifier: MIT */
#ifndef TESSERA_PATTERNS_H
#define TESSERA_PATTERNS_H
#include <stddef.h>
#include <stdint.h>
#include "engine.h"
#define TG_RLE_CAP 8192
#define TG_SNAPSHOT_SIZE (20+TG_N+4)
unsigned tg_catalog_count(void);
const char *tg_catalog_name(unsigned index);
int tg_catalog_load(TG *g,unsigned index);
int tg_rle_import(TG *g,const char *text,size_t len);
size_t tg_rle_export(const TG *g,char *out,size_t cap);
int tg_snapshot_encode(const TG *g,uint8_t out[TG_SNAPSHOT_SIZE]);
int tg_snapshot_decode(TG *g,const uint8_t *in,size_t len);
#endif
