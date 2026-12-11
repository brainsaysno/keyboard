/* SPDX-License-Identifier: MIT */

// Plain C with no Zephyr or LVGL includes, so it compiles on the host.

#include "left_screen.h"

#include <stdio.h>

#include "pixel.h"

static const char *const bluetooth_icon[] = {
    "...#...", "...##..", "...#.#.", "#..#..#", ".#.#.#.", "..###..",
    ".#.#.#.", "#..#..#", "...#.#.", "...##..", "...#...",
};
static const char *const bolt_icon[] = {
    "...##", "..##.", ".##..", "#####", "..##.", ".##..", "##...",
};

static const struct pixel_font small = {1, 1, 1, PIXEL_INK};

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

bool left_screen_pairing(const struct left_screen *s) {
    return !s->usb_output && !s->connected && !(s->paired & (1u << s->profile));
}

static void dotted_rect(uint8_t *frame, int x, int y, int width, int height) {
    pixel_hline(frame, x, x + width - 1, y, 2);
    pixel_hline(frame, x, x + width - 1, y + height - 1, 2);
    pixel_vline(frame, x, y, y + height - 1, 2);
    pixel_vline(frame, x + width - 1, y, y + height - 1, 2);
}

// Body width x height plus a 2 px nub. An unknown (negative) or low level inverts the icon.
static void battery_icon(uint8_t *frame, int x, int y, int level, bool charging) {
    const int width = 21, height = 10, nub = 5;

    if (level < 0) {
        dotted_rect(frame, x, y, width, height);
    } else {
        pixel_rect(frame, x, y, width, height);
        int percent = level > 100 ? 100 : level;
        pixel_fill(frame, x + 2, y + 2, ((width - 4) * percent + 50) / 100, height - 4, PIXEL_INK);
    }
    pixel_fill(frame, x + width, y + (height - nub) / 2, 2, nub, PIXEL_INK);
    if (charging) {
        pixel_fill(frame, x + (width - 7) / 2, y + 1, 7, height - 2, PIXEL_CLEAR);
        pixel_bitmap(frame, x + (width - 5) / 2, y + (height - 7) / 2, bolt_icon,
                     ARRAY_LEN(bolt_icon), 1);
    }
    if (level <= 20) {
        pixel_fill(frame, x - 1, y - 1, width + 4, height + 2, PIXEL_FLIP);
    }
}

static void percent_label(char *out, size_t size, int level) {
    if (level < 0) {
        snprintf(out, size, "--");
    } else {
        snprintf(out, size, "%d", level);
    }
}

static const char *state_word(const struct left_screen *s) {
    if (s->usb_output) {
        return s->usb_powered ? "CHARGING" : "CONNECTED";
    }
    if (s->connected) {
        return "CONNECTED";
    }
    return left_screen_pairing(s) ? "PAIRING" : "SEARCHING";
}

// Filled: selected. Outline: paired. Dotted: empty.
static void profile_boxes(uint8_t *frame, const struct left_screen *s, int y) {
    for (int i = 0; i < LEFT_SCREEN_PROFILES; i++) {
        const int x = i * 14;
        const bool active = !s->usb_output && i == s->profile;
        const char digit[] = {(char)('1' + i), '\0'};

        if (active) {
            pixel_fill(frame, x, y, 12, 20, PIXEL_INK);
        } else if (s->paired & (1u << i)) {
            pixel_rect(frame, x, y, 12, 20);
        } else {
            dotted_rect(frame, x, y, 12, 20);
        }
        pixel_text(frame, x + 4, y + 3, digit,
                   &(struct pixel_font){1, 2, 1, active ? PIXEL_CLEAR : PIXEL_INK});
    }
}

// The widest of 3, 2 or 1 that fits the screen, centred.
static void layer_name(uint8_t *frame, int y, const char *name) {
    for (int sx = 3; sx >= 1; sx--) {
        const struct pixel_font font = {sx, 4, 1, PIXEL_INK};
        const int width = pixel_text_width(name, &font);
        if (width <= DASHBOARD_WIDTH) {
            pixel_text(frame, (DASHBOARD_WIDTH - width) / 2, y, name, &font);
            return;
        }
    }
}

void left_screen_render(uint8_t *frame, const struct left_screen *s, bool blink_on) {
    const int right = DASHBOARD_WIDTH - 1;
    char label[sizeof("-2147483648")];

    pixel_clear(frame);

    battery_icon(frame, 1, 2, s->battery_left, s->usb_powered);
    percent_label(label, sizeof(label), s->battery_left);
    pixel_text(frame, 0, 15, label, &small);
    battery_icon(frame, 44, 2, s->battery_right, false);
    percent_label(label, sizeof(label), s->battery_right);
    pixel_text(frame, 66 - pixel_text_width(label, &small), 15, label, &small);
    pixel_hline(frame, 0, right, 25, 1);

    if (s->usb_output) {
        const struct pixel_font big = {4, 4, 4, PIXEL_INK};
        pixel_text(frame, (DASHBOARD_WIDTH - pixel_text_width("USB", &big)) / 2, 37, "USB", &big);
    } else {
        const char number[] = {(char)('1' + s->profile), '\0'};
        pixel_bitmap(frame, 1, 34, bluetooth_icon, ARRAY_LEN(bluetooth_icon), 2);
        pixel_text(frame, 24, 30, number, &(struct pixel_font){6, 6, 6, PIXEL_INK});
        if (!(s->paired & (1u << s->profile))) {
            pixel_text(frame, 0, 62, "NEW", &small);
        }
    }
    const char *word = state_word(s);
    const int width = pixel_text_width(word, &small), x = (DASHBOARD_WIDTH - width) / 2;
    pixel_text(frame, x, 76, word, &small);
    if (!s->usb_output && !s->connected && (!left_screen_pairing(s) || blink_on)) {
        pixel_fill(frame, x - 1, 75, width + 2, 9, PIXEL_FLIP);
    }
    pixel_hline(frame, 0, right, 86, 1);

    profile_boxes(frame, s, 89);
    pixel_hline(frame, 0, right, 113, 2);
    layer_name(frame, 123, s->layer);
}
