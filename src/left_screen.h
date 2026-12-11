/* SPDX-License-Identifier: MIT */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dashboard_protocol.h"

#define LEFT_SCREEN_PROFILES 5
#define LEFT_SCREEN_LAYER_MAX 15
// PAIRING alternates between inverted and plain this often.
#define LEFT_SCREEN_BLINK_MS 600

struct left_screen {
    int battery_left;  // percent
    int battery_right; // percent, or -1 while the right half is disconnected
    bool usb_powered;
    bool usb_output; // keys go to the USB host instead of a Bluetooth profile
    int profile;     // active Bluetooth profile, from 0
    bool connected;  // the active profile's device is connected
    uint8_t paired;  // bit n: profile n has a paired device
    char layer[LEFT_SCREEN_LAYER_MAX + 1];
};

// The active profile has no paired device and waits for one.
bool left_screen_pairing(const struct left_screen *s);

// Draws the left half's status screen into frame (DASHBOARD_FRAME_SIZE bytes, packed as in
// dashboard_protocol.h, a set bit lit). blink_on is the half of the blink cycle in which PAIRING
// is inverted.
void left_screen_render(uint8_t *frame, const struct left_screen *s, bool blink_on);
