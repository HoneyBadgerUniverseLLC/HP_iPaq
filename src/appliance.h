/* SPDX-License-Identifier: MIT */
#ifndef TESSERA_APPLIANCE_H
#define TESSERA_APPLIANCE_H
#include <stdint.h>
#include "engine.h"
#define SCREEN_W 240
#define SCREEN_H 320
#define CELL 4
#define GRID_X 24
#define GRID_Y 36
typedef struct {
    TG grid;
    unsigned running, rate, pattern, cx, cy, painting, brush;
    uint32_t last_us, rng;
} Appliance;
void appliance_init(Appliance *a);
void appliance_action(Appliance *a, char key);
int appliance_tick(Appliance *a, uint32_t us);
int appliance_touch(Appliance *a, int x, int y, unsigned pressed);
void appliance_draw(const Appliance *a, uint16_t *fb);
#endif
