/* SPDX-License-Identifier: MIT */

#include "frame_canvas.h"

#include <string.h>

#include "dashboard_protocol.h"

// The panel's own orientation; the frame is portrait, rotated 90 degrees clockwise onto it.
#define PANEL_WIDTH DASHBOARD_HEIGHT
#define PANEL_HEIGHT DASHBOARD_WIDTH

static lv_color_t panel_buf[PANEL_WIDTH * PANEL_HEIGHT];
static lv_obj_t *canvas;

void frame_canvas_create(lv_obj_t *screen) {
    canvas = lv_canvas_create(screen);
    lv_canvas_set_buffer(canvas, panel_buf, PANEL_WIDTH, PANEL_HEIGHT, LV_IMG_CF_TRUE_COLOR);
    lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, 0, 0);
}

bool frame_canvas_ready(void) { return canvas != NULL; }

void frame_canvas_show(const uint8_t *frame) {
    static uint8_t shown[DASHBOARD_FRAME_SIZE];
    static bool drawn;

    if (drawn && memcmp(shown, frame, sizeof(shown)) == 0) {
        return;
    }
    memcpy(shown, frame, sizeof(shown));
    drawn = true;

    // The panel is MONO01 (1 = white), and Zephyr's mono LVGL driver writes lv_color_black() as
    // a 1 bit, so lv_color_black() lights the pixel.
    for (int y = 0; y < DASHBOARD_HEIGHT; y++) {
        const uint8_t *row = frame + y * DASHBOARD_STRIDE;
        for (int x = 0; x < DASHBOARD_WIDTH; x++) {
            bool lit = row[x >> 3] & (0x80 >> (x & 7));
            panel_buf[x * PANEL_WIDTH + (PANEL_WIDTH - 1 - y)] =
                lit ? lv_color_black() : lv_color_white();
        }
    }
    lv_obj_invalidate(canvas);
}
