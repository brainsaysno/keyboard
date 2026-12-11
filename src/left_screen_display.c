/* SPDX-License-Identifier: MIT */

// Left half: the status screen from left_screen.c, redrawn when a battery level, the output, the
// Bluetooth profile or the layer changes, and every LEFT_SCREEN_BLINK_MS while a profile pairs.

#include <string.h>
#include <zephyr/kernel.h>
#include <lvgl.h>
#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/display/status_screen.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/split/central.h>
#include <zmk/usb.h>

#include "frame_canvas.h"
#include "left_screen.h"

BUILD_ASSERT(ZMK_BLE_PROFILE_COUNT == LEFT_SCREEN_PROFILES,
             "the screen draws one box per Bluetooth profile");

// Display thread only.
static struct left_screen shown;
static bool blink_on = true;

static void blink(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(blink_work, blink);

static void draw(void) {
    static uint8_t frame[DASHBOARD_FRAME_SIZE];

    left_screen_render(frame, &shown, blink_on);
    frame_canvas_show(frame);
}

static void blink(struct k_work *work) {
    blink_on = !blink_on;
    draw();
    k_work_schedule_for_queue(zmk_display_work_q(), &blink_work, K_MSEC(LEFT_SCREEN_BLINK_MS));
}

static void update(struct left_screen state) {
    shown = state;
    if (left_screen_pairing(&shown)) {
        // k_work_schedule leaves a blink that is already due in place.
        k_work_schedule_for_queue(zmk_display_work_q(), &blink_work, K_MSEC(LEFT_SCREEN_BLINK_MS));
    } else {
        k_work_cancel_delayable(&blink_work);
        blink_on = true;
    }
    draw();
}

static struct left_screen current(const zmk_event_t *eh) {
    struct left_screen state = {
        .battery_left = zmk_battery_state_of_charge(),
        .battery_right = -1,
        .usb_powered = zmk_usb_is_powered(),
        .usb_output = zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB,
        .profile = zmk_ble_active_profile_index(),
        .connected = zmk_ble_active_profile_is_connected(),
    };
    uint8_t level;

    // The central reports 0 until the right half connects and again once it disconnects.
    if (zmk_split_central_get_peripheral_battery_level(0, &level) == 0 && level > 0) {
        state.battery_right = level;
    }
    for (int i = 0; i < LEFT_SCREEN_PROFILES; i++) {
        if (!zmk_ble_profile_is_open(i)) {
            state.paired |= 1u << i;
        }
    }
    const char *name = zmk_keymap_layer_name(
        zmk_keymap_layer_index_to_id(zmk_keymap_highest_layer_active()));
    strncpy(state.layer, name != NULL ? name : "", LEFT_SCREEN_LAYER_MAX);
    return state;
}

ZMK_DISPLAY_WIDGET_LISTENER(left_screen, struct left_screen, update, current);
ZMK_SUBSCRIPTION(left_screen, zmk_battery_state_changed);
ZMK_SUBSCRIPTION(left_screen, zmk_peripheral_battery_state_changed);
ZMK_SUBSCRIPTION(left_screen, zmk_usb_conn_state_changed);
ZMK_SUBSCRIPTION(left_screen, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(left_screen, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(left_screen, zmk_layer_state_changed);

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

    frame_canvas_create(screen);
    left_screen_init();
    return screen;
}
