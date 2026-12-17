/* SPDX-License-Identifier: MIT */
#ifndef TESSERA_QEMU_INPUT_H
#define TESSERA_QEMU_INPUT_H
#include "appliance.h"
void input_init(Appliance *a);
int input_poll(Appliance *a);
#endif
