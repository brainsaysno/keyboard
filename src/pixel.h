/* SPDX-License-Identifier: MIT */

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "dashboard_protocol.h"

// Port of the FB drawing surface in macos/companion/render.js, on a frame packed as in
// dashboard_protocol.h with a set bit as ink. Plain C with no Zephyr or LVGL includes, so the
// host tests can compile it. Pixels outside the frame are skipped.

// render.js draws a "⊔" (inbox) glyph; strings spell it as this byte.
#define PIXEL_INBOX "\x01"

// render.js v: 0, 1, 2.
enum pixel_mode { PIXEL_CLEAR, PIXEL_INK, PIXEL_FLIP };

// render.js text() options: glyphs are sx x sy blocks with gap pixels between glyphs.
struct pixel_font {
    int sx;
    int sy;
    int gap;
    enum pixel_mode mode;
};

// Clears every pixel, padding bits included.
void pixel_clear(uint8_t *frame);
// Flips every pixel, leaving the padding bits clear.
void pixel_invert(uint8_t *frame);
void pixel_fill(uint8_t *frame, int x, int y, int width, int height, enum pixel_mode mode);
void pixel_hline(uint8_t *frame, int x0, int x1, int y, int step);
void pixel_vline(uint8_t *frame, int x, int y0, int y1, int step);
void pixel_rect(uint8_t *frame, int x, int y, int width, int height);
// rows spell the bitmap with '#' for ink; each pixel becomes a scale x scale block.
void pixel_bitmap(uint8_t *frame, int x, int y, const char *const *rows, size_t count, int scale);
// Lowercase letters draw as uppercase; characters without a glyph draw as an empty box.
int pixel_text_width(const char *str, const struct pixel_font *font);
void pixel_text(uint8_t *frame, int x, int y, const char *str, const struct pixel_font *font);
