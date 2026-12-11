<img width="100%" alt="Both halves of my Corne on the desk with their screens on, and a mate between them" src="docs/images/keyboard.jpg"/>

<p align="center">zmk config for my personal keyboard</p>

A [Corne](https://github.com/foostan/crkbd) is a minimalist split keyboard with just 21 keys per half. Mine runs [ZMK](https://zmk.dev/) on nice!nano v2 controllers. It's a pocketable build, in a custom case I modeled and 3D printed. Each half has a nice!view screen, with a work dashboard for meetings and PRs on the right and battery and connection status on the left.

This repo has the keymap, a ZMK module with the firmware for both screens, and the Mac app that draws the dashboard.

## Right screen

A small Mac app, [corne-companion](docs/companion.md), draws the right half's screen and sends it to the keyboard over Bluetooth. It shows the coding agents waiting on me, my next meeting, and the pull requests I need to review or merge.

<p align="center">
  <img src="docs/images/dashboard.gif" width="290" alt="The right screen through a workday: an agent asking a question, a meeting countdown, ON AIR during a call, and pull request counts"/>
  &nbsp;&nbsp;
  <img src="docs/images/dashboard-anatomy.png" width="520" alt="The right screen's four zones: agents waiting, next meeting, pull requests to review, and my pull requests"/>
</p>

It updates at most once a minute, so it never gets in the way of typing, and changing what it shows needs no firmware flash.

## Left screen

The left half draws its own screen: both batteries, the Bluetooth profile and whether it's connected, searching or pairing, and the current layer. It needs nothing on the Mac.

<p align="center">
  <img src="docs/images/left-screen.gif" width="290" alt="The left screen showing a connected Bluetooth profile, layer changes, searching, pairing, low battery and USB"/>
  &nbsp;&nbsp;
  <img src="docs/images/left-screen-anatomy.png" width="520" alt="The left screen's four zones: both batteries, active connection, five Bluetooth profiles and current layer"/>
</p>

## Keys

- **Ctrl/Esc:** tap for Esc, hold for Ctrl. It lives in the firmware, so it works on an iPad too.
- **Mouse keys:** move the pointer with Lower+N/M/comma/period, hold Shift to scroll in any direction, and click with the right thumb keys.
- **Headphone modes:** Raise+X and Raise+C switch AirPods or a Sony WH-1000XM5 between noise cancellation and transparency, through the companion app.
- **Clipboard history:** Lower+C sends `F18`, which a Raycast hotkey turns into Raycast's clipboard history.
- **Dictation:** a Globe key for Wispr Flow.
- **Media, volume and brightness** on Raise, and **five Bluetooth devices** one keypress apart.

The full layout and every key are in [docs/layout.md](docs/layout.md).

## Build and flash

GitHub Actions builds three files on every push: `corne_left` (with the status screen), `corne_right` (with the dashboard display), and `settings_reset`. Download them from the run's artifacts. Pushes to `main` also publish them as a release.

To flash a half, connect it by USB-C, double-tap its reset button, and copy its `.uf2` onto the `NICENANO` drive that appears. The drive disappears when it's done.

- **Keymap or left-screen changes:** flash only the left half; ZMK runs the keymap there.
- **Right-screen firmware changes:** flash the right half.
- **First install, or changes to how the halves talk:** flash both.

Without the companion app, the right screen shows "NO DATA" and the keyboard works normally.

## Companion macOS app

[corne-companion](docs/companion.md) draws the right screen and handles the headphone keys. Install it with `gh` logged in:

```sh
macos/companion/install.sh
```

Then set your GitHub repository in `~/.config/corne-companion/config.json` and run it again. [docs/companion.md](docs/companion.md) has the details.

Two more settings on the Mac:

- **Clipboard history:** in Raycast Settings → Extensions → Clipboard History, record the hotkey by pressing Lower+C, which sends `F18`.
- **Scrolling:** turn off macOS mouse-wheel acceleration, which otherwise makes a held scroll key start slowly and then race. This applies to every mouse:

  ```sh
  defaults write -g com.apple.scrollwheel.scaling -float -1
  ```

## Troubleshooting

- **The Mac shows the Corne stuck "connecting":** macOS's Bluetooth LE process can hold stale state. Run `sudo killall -9 BTLEServer` (macOS restarts it), then reconnect.
- **A screen looks garbled after flashing:** the half is still in its bootloader, which doesn't drive the screen, because the copy was cut short. Double-tap reset and copy the file again, with a different cable or port if it keeps failing.
- **The right screen or the headphone keys:** see [the companion app's troubleshooting](docs/companion.md#troubleshooting).

## Development

Run `python3 -m unittest discover -s tests -v` to check the keymap, the Shift-scroll helper, the "NO DATA" screen against render.js, and the companion app's pull request, meeting, and frame-diff logic. The tests need a C compiler, `swiftc`, and `node`. They don't replace a firmware build or trying it on the keyboard.

Feel free to use or adapt any of this for your own build.
