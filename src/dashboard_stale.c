/* SPDX-License-Identifier: MIT */

// Port of renderStale() in macos/companion/render.js, which is the reference: the right half
// draws this screen itself because it has to appear when the Mac app is not running. Plain C
// with no Zephyr or LVGL includes, so tests/test_dashboard.py can compile it on the host and
// compare it with render.js pixel for pixel.

#include "dashboard_stale.h"

#include <string.h>

#include "pixel.h"

static const char *const calendar_icon[] = {
    ".#...#.", "#######", "#.....#", "#.#.#.#", "#.....#", "#.#.#.#", "#######",
};

static void text(uint8_t *frame, int x, int y, const char *str, int scale) {
    pixel_text(frame, x, y, str, &(struct pixel_font){scale, scale, scale, PIXEL_INK});
}

static void rtext(uint8_t *frame, int right, int y, const char *str) {
    static const struct pixel_font small = {1, 1, 1, PIXEL_INK};
    pixel_text(frame, right - pixel_text_width(str, &small) + 1, y, str, &small);
}

static char *put_uint(char *out, uint32_t n) {
    char digits[10];
    int count = 0;
    do {
        digits[count++] = (char)('0' + n % 10);
        n /= 10;
    } while (n != 0);
    while (count > 0) {
        *out++ = digits[--count];
    }
    return out;
}

// render.js ageLbl(): minutes, then whole hours, days, weeks.
static char *put_age(char *out, uint32_t mins) {
    if (mins < 60) {
        out = put_uint(out, mins);
        *out++ = 'M';
    } else if (mins < 1440) {
        out = put_uint(out, mins / 60);
        *out++ = 'H';
    } else if (mins < 10080) {
        out = put_uint(out, mins / 1440);
        *out++ = 'D';
    } else {
        out = put_uint(out, mins / 10080);
        *out++ = 'W';
    }
    return out;
}

void dashboard_stale_render(uint8_t *frame, bool never, uint32_t mins) {
    static const struct {
        int y;
        const char *label;
    } my_prs[] = {{136, "READY"}, {144, "IN REVIEW"}, {152, "NOT ASKED"}};
    const int right = DASHBOARD_WIDTH - 1;

    pixel_clear(frame);
    text(frame, 0, 1, PIXEL_INBOX "-", 1);
    pixel_hline(frame, 0, right, 10, 1);
    pixel_bitmap(frame, 0, 14, calendar_icon, sizeof(calendar_icon) / sizeof(calendar_icon[0]), 1);
    text(frame, 10, 14, "NO DATA", 1);
    text(frame, 0, 26, "--", 5);
    if (never) {
        text(frame, 0, 66, "WAITING FOR", 1);
        text(frame, 0, 76, "MAC APP", 1);
    } else {
        char line[sizeof("LAST 4294967295W AGO")] = "LAST ";
        char *end = put_age(line + strlen(line), mins);
        strcpy(end, " AGO");
        text(frame, 0, 66, line, 1);
        text(frame, 0, 76, "CHECK MAC", 1);
    }
    pixel_hline(frame, 0, right, 86, 1);
    text(frame, 0, 89, "TO REVIEW", 1);
    text(frame, 0, 98, "-", 4);
    pixel_hline(frame, 0, right, 126, 2);
    text(frame, 0, 128, "MY PRS", 1);
    for (size_t i = 0; i < sizeof(my_prs) / sizeof(my_prs[0]); i++) {
        text(frame, 0, my_prs[i].y, my_prs[i].label, 1);
        rtext(frame, right, my_prs[i].y, "-");
    }
    // render.js packs ink as a 0 bit.
    pixel_invert(frame);
}
