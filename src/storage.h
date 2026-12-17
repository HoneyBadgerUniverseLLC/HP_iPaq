/* SPDX-License-Identifier: MIT */
#ifndef TESSERA_STORAGE_H
#define TESSERA_STORAGE_H
#include <stdint.h>
#include <stddef.h>
#define TOS_SECTOR 512
#define TOS_CARD_FILE_MAX 8192
typedef int (*TosReadSector)(void *context,uint32_t sector,uint8_t data[TOS_SECTOR]);
typedef struct {void *context;TosReadSector read;uint32_t sectors;} TosBlockDevice;
typedef struct {
 TosBlockDevice dev;
 uint32_t base,total,fat_start,fat_size,root_start,root_sectors,data_start,clusters,root_cluster;
 unsigned kind,spc;
 uint8_t sector[TOS_SECTOR];
} TosFat;
enum {TOS_FAT_OK=1,TOS_FAT_NOT_FOUND=0,TOS_FAT_BAD=-1,TOS_FAT_IO=-2,TOS_FAT_LARGE=-3};
int tos_fat_mount(TosFat *f,const TosBlockDevice *d);
/* Exact uppercase 8.3 short filename (11-byte directory form); root only. */
int tos_fat_read(TosFat *f,const char name[11],uint8_t *out,size_t cap,size_t *length);
#endif
