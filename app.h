/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Daniel Zeug */
/* HAKKE: a 90s Rotterdam gabber machine for the FM-1. The app's half of the contract with the platform. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "HAKKE"
#define APP_SPLASH_RGB RGB(255, 140, 0)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_SONG0, OBJ_NOBJ = OBJ_SONG0 + 8 };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0x97000u, 0x99000u, 0x9B000u, 0x9D000u, 0x9F000u, 0xA1000u, 0xA3000u, 0xA5000u}

#define APP_FILE_OBJS {{OBJ_SETTINGS, PLAT_FK_SETTINGS, PLAT_FF_READ | PLAT_FF_WRITE, "settings"}, \
    {OBJ_SONG0 + 0, PLAT_FK_PROJECT, PLAT_FF_READ | PLAT_FF_WRITE, "song1"}, {OBJ_SONG0 + 1, PLAT_FK_PROJECT, PLAT_FF_READ | PLAT_FF_WRITE, "song2"}, \
    {OBJ_SONG0 + 2, PLAT_FK_PROJECT, PLAT_FF_READ | PLAT_FF_WRITE, "song3"}, {OBJ_SONG0 + 3, PLAT_FK_PROJECT, PLAT_FF_READ | PLAT_FF_WRITE, "song4"}, \
    {OBJ_SONG0 + 4, PLAT_FK_PROJECT, PLAT_FF_READ | PLAT_FF_WRITE, "song5"}, {OBJ_SONG0 + 5, PLAT_FK_PROJECT, PLAT_FF_READ | PLAT_FF_WRITE, "song6"}, \
    {OBJ_SONG0 + 6, PLAT_FK_PROJECT, PLAT_FF_READ | PLAT_FF_WRITE, "song7"}, {OBJ_SONG0 + 7, PLAT_FK_PROJECT, PLAT_FF_READ | PLAT_FF_WRITE, "song8"}}
int app_file_busy(void);
void app_file_changed(uint32_t obj);

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
