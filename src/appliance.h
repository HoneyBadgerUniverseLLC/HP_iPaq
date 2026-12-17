/* SPDX-License-Identifier: MIT */
#ifndef TESSERA_APPLIANCE_H
#define TESSERA_APPLIANCE_H
#include <stdint.h>
#include "engine.h"
#include "patterns.h"
#define SCREEN_W 240
#define SCREEN_H 320
#define CELL 4
#define GRID_X 24
#define GRID_Y 36
typedef struct {
    TG grid;
    unsigned running, rate, pattern, cx, cy, painting, brush;
    uint32_t last_us, rng;
    uint8_t undo[TG_SNAPSHOT_SIZE], slot[TG_SNAPSHOT_SIZE];
    unsigned can_undo, has_slot, page, seed_index;
    unsigned card_supported, card_request, card_result;
    int pointer_x, pointer_y;
    unsigned pointer_visible;
} Appliance;
void appliance_init(Appliance *a);
void appliance_action(Appliance *a, char key);
int appliance_tick(Appliance *a, uint32_t us);
int appliance_touch(Appliance *a, int x, int y, unsigned pressed);
int appliance_import_snapshot(Appliance *a,const uint8_t *data,size_t len);
int appliance_import_rle(Appliance *a,const char *data,size_t len);
void appliance_draw(const Appliance *a, uint16_t *fb);
#endif
