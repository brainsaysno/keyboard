/* SPDX-License-Identifier: MIT */

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <lvgl.h>

// The nice!view as one LVGL canvas showing a portrait frame packed as in dashboard_protocol.h.
// Display thread only.

void frame_canvas_create(lv_obj_t *screen);
bool frame_canvas_ready(void);
// A set bit lights the pixel. Showing the frame already on screen does nothing.
void frame_canvas_show(const uint8_t *frame);
